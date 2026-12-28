// Copyright (C) 2026 JKX
#include "ActorContact.h"

static idCVar cg_shadows( "cg_shadows", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER,
						  "Actor shadows and water wakes. Mode 1 also draws contact marks." );
static idCVar r_shadowRange( "r_shadowRange", "1000", CVAR_GAME | CVAR_ARCHIVE | CVAR_FLOAT,
							 "Academy campaign contact shadow range" );

static bool ShadowEligible( const idActor &actor ) {
	const jkxMultiplayerPlayer *player =
		actor.IsType( jkxMultiplayerPlayer::Type ) ? static_cast<const jkxMultiplayerPlayer *>( &actor ) : NULL;
	const bool cloaked = player ? player->Cloaked( )
								: actor.spawnArgs.GetBool( "cloaked" ) || actor.spawnArgs.GetBool( "saboteurCloaked" );
	return jkx::ActorShadow( jkx::GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer ),
							 cg_shadows.GetInteger( ), cloaked, actor.health <= 0, player && player->MindTrickHidden( ),
							 !idStr::Icmp( actor.spawnArgs.GetString( "npc_class" ), "sand_creature" ) );
}

bool idActor::CastActorShadow( ) const {
	// Academy replaces stencil shadows with temporary marks during camera playback.
	return ShadowEligible( *this ) &&
		   !( cg_shadows.GetInteger( ) == 2 &&
			  jkx::ContactShadow( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ), 2,
								  gameLocal.inCinematic ) );
}

class jkxActorContact {
	struct shadowMark_t {
		int			   handle = -1;
		idRenderModel *model  = NULL;
		idVec3		   point;
		idVec3		   normal;
		float		   radius;
		float		   yaw;
		float		   fraction;
	};

	struct ripple_t {
		int	   handle = -1;
		int	   start  = 0;
		idVec3 origin;
		idVec3 normal;
		float  radius;
		float  alpha;
		float  angle;
		float  spin;
	};

	idList<ripple_t> ripples;
	shadowMark_t	 shadows[ 3 ];
	int				 wake	  = -1;
	int				 nextWake = 0;
	int				 frame	  = -1;
	idRandom		 random;

	static void Free( int &handle ) {
		if ( handle >= 0 ) {
			gameRenderWorld->FreeEntityDef( handle );
			handle = -1;
		}
	}

	static void Mark( idActor &actor, int &handle, const idVec3 &point, const idVec3 &normal, float angle, float radius,
					  float alpha ) {
		const bool		  academy  = actor.GetGameTitle( ) == jkx::GAME_JK3;
		const char		 *name	   = academy ? "jk3/actor/wake" : "jk2/actor/wake";
		const idMaterial *material = declManager->FindMaterial( name, false );
		if ( !material ) {
			Free( handle );
			return;
		}
		// Native _sprite vertices are in local YZ. Rotate about the contact
		// normal instead of orienting the quad towards the camera.
		renderEntity_t mark = { };
		mark.entityNum		= actor.entityNumber;
		mark.hModel			= renderModelManager->FindModel( "_sprite" );
		mark.customShader	= material;
		mark.noShadow		= true;
		mark.origin			= point + 0.25f * normal;
		mark.axis			= idAngles( 0, 0, angle ).ToMat3( ) * normal.ToMat3( );
		mark.bounds			= idBounds( vec3_origin ).Expand( radius );
		for ( int i = 0; i < 3; ++i ) {
			mark.shaderParms[ i ] = alpha;
		}
		mark.shaderParms[ SHADERPARM_ALPHA ]		 = alpha;
		mark.shaderParms[ SHADERPARM_SPRITE_WIDTH ]	 = 2 * radius;
		mark.shaderParms[ SHADERPARM_SPRITE_HEIGHT ] = 2 * radius;
		if ( handle < 0 ) {
			handle = gameRenderWorld->AddEntityDef( &mark );
		} else {
			gameRenderWorld->UpdateEntityDef( handle, &mark );
		}
	}

	// CG_ImpactMark asks for temporary fragments. Project onto the visible
	// world triangles without leaving permanent decals behind a moving actor.
	static void ProjectShadow( idActor &actor, shadowMark_t &mark, const trace_t &trace, float yaw, float radius ) {
		const idVec3 &point	 = trace.endpos;
		const idVec3 &normal = trace.c.normal;
		if ( mark.handle >= 0 && mark.point == point && mark.normal == normal && mark.radius == radius &&
			 mark.yaw == yaw && mark.fraction == trace.fraction ) {
			return;
		}
		const char *name = actor.GetGameTitle( ) == jkx::GAME_JK3 ? "jk3/actor/markShadow" : "jk2/actor/markShadow";
		const idMaterial *material = declManager->FindMaterial( name, false );
		if ( !material ) {
			Free( mark.handle );
			return;
		}

		// CG_ImpactMark rotates the least parallel coordinate axis around the hit normal.
		int least = 0;
		for ( int i = 1; i < 3; ++i ) {
			if ( idMath::Fabs( normal[ i ] ) < idMath::Fabs( normal[ least ] ) ) {
				least = i;
			}
		}
		idVec3 tangent = mat3_identity[ least ] - normal * normal[ least ];
		tangent.Normalize( );
		idMat3 axis;
		axis[ 0 ] = normal;
		float sine;
		float cosine;
		idMath::SinCos( DEG2RAD( yaw ), sine, cosine );
		axis[ 2 ]				= cosine * tangent + sine * normal.Cross( tangent );
		axis[ 1 ]				= normal.Cross( axis[ 2 ] );
		const idPlane  planes[] = { idPlane( axis[ 1 ], -radius ), idPlane( -axis[ 1 ], -radius ),
									idPlane( axis[ 2 ], -radius ), idPlane( -axis[ 2 ], -radius ),
									idPlane( normal, -20 ),		   idPlane( -normal, -32 ) };
		const idBounds bounds	= idBounds( point ).Expand( radius * 1.415f + 32 );
		int			   areas[ 64 ];
		const int	   count = gameRenderWorld->BoundsInAreas( bounds, areas, 64 );
		idVec3		   points[ 384 ];
		int			   sizes[ 128 ];
		int			   vertices	 = 0;
		int			   fragments = 0;
		for ( int i = 0; i < count && fragments < 128; ++i ) {
			const idRenderModel *world = renderModelManager->CheckModel( va( "_area%i", areas[ i ] ) );
			if ( !world || !world->IsStaticWorldModel( ) ) {
				continue;
			}
			for ( int s = 0; s < world->NumBaseSurfaces( ) && fragments < 128; ++s ) {
				const modelSurface_t *surface = world->Surface( s );
				const srfTriangles_t *geo	  = surface ? surface->geometry : NULL;
				if ( !geo || !geo->verts || !geo->indexes || !surface->shader || surface->shader->NoFragment( ) ||
					 !geo->bounds.IntersectsBounds( bounds ) ) {
					continue;
				}
				for ( int k = 0; k + 2 < geo->numIndexes && fragments < 128; k += 3 ) {
					idVec3	 triangle[ 3 ];
					idBounds face;
					face.Clear( );
					for ( int v = 0; v < 3; ++v ) {
						triangle[ v ] = geo->verts[ geo->indexes[ k + v ] ].xyz;
						face.AddPoint( triangle[ v ] );
					}
					if ( !face.IntersectsBounds( bounds ) ) {
						continue;
					}
					idPlane plane;
					if ( !plane.FromPoints( triangle[ 0 ], triangle[ 1 ], triangle[ 2 ] ) ||
						 plane.Normal( ) * normal < 0.1f ) {
						continue;
					}
					for ( idVec3 &v : triangle ) {
						v -= point;
					}
					idFixedWinding winding( triangle, 3 );
					for ( const idPlane &clip : planes ) {
						if ( !winding.ClipInPlace( clip, 0.01f, true ) ) {
							break;
						}
					}
					const int size = winding.GetNumPoints( );
					if ( size < 3 || vertices + size > 384 ) {
						continue;
					}
					sizes[ fragments++ ] = size;
					for ( int v = 0; v < size; ++v ) {
						points[ vertices++ ] = winding[ v ].ToVec3( );
					}
				}
			}
		}
		if ( !fragments ) {
			Free( mark.handle );
			return;
		}
		mark.point	  = point;
		mark.normal	  = normal;
		mark.yaw	  = yaw;
		mark.radius	  = radius;
		mark.fraction = trace.fraction;
		if ( !mark.model ) {
			mark.model = renderModelManager->AllocModel( );
		}
		mark.model->InitEmpty( "_actor_shadow" );
		const float fade = 1 - trace.fraction;
		const dword color =
			PackColor( gameLocal.isMultiplayer ? idVec4( fade, fade, fade, 1 ) : idVec4( 1, 1, 1, fade ) );
		srfTriangles_t &mesh = *mark.model->AllocSurfaceTriangles( vertices, 3 * ( vertices - 2 * fragments ) );
		mesh.numVerts		 = vertices;
		mesh.numIndexes		 = 0;
		mesh.bounds.Clear( );
		for ( int i = 0; i < vertices; ++i ) {
			idDrawVert &v = mesh.verts[ i ];
			v.Clear( );
			v.xyz = points[ i ];
			v.st.Set( jkx::ShadowTexCoord( v.xyz * axis[ 1 ], radius ),
					  jkx::ShadowTexCoord( v.xyz * axis[ 2 ], radius ) );
			v.SetColor( color );
			mesh.bounds.AddPoint( v.xyz );
		}
		int base = 0;
		for ( int i = 0; i < fragments; ++i ) {
			for ( int v = 2; v < sizes[ i ]; ++v ) {
				mesh.indexes[ mesh.numIndexes++ ] = base;
				mesh.indexes[ mesh.numIndexes++ ] = base + v - 1;
				mesh.indexes[ mesh.numIndexes++ ] = base + v;
			}
			base += sizes[ i ];
		}
		modelSurface_t surface = { };
		surface.geometry	   = &mesh;
		surface.shader		   = material;
		mark.model->AddSurface( surface );
		renderEntity_t entity = { };
		entity.entityNum	  = actor.entityNumber;
		entity.hModel		  = mark.model;
		entity.origin		  = point + 0.25f * normal;
		entity.axis			  = mat3_identity;
		entity.bounds		  = mesh.bounds.Expand( 1 );
		entity.noShadow		  = true;
		entity.forceUpdate	  = true;
		if ( mark.handle < 0 ) {
			mark.handle = gameRenderWorld->AddEntityDef( &entity );
		} else {
			gameRenderWorld->UpdateEntityDef( mark.handle, &entity );
		}
	}

	void Shadow( idActor &actor, int index, const idVec3 &origin, int radius, float yaw ) {
		const float	   width = gameLocal.isMultiplayer ? 15.0f : 7.0f;
		const idBounds box( idVec3( -width, -width, 0 ), idVec3( width, width, 2 ) );
		trace_t		   trace;
		const idClip  *world = gameLocal.GetEntityClipWorld( &actor );
		if ( !world || !world->GetWorldCollisionModel( ) ) {
			Free( shadows[ index ].handle );
			return;
		}
		const idTraceModel hull( box );
		collisionModelManager->Translation( &trace, origin, origin - idVec3( 0, 0, 128 ), &hull, mat3_identity,
											CONTENTS_SOLID | CONTENTS_PLAYERCLIP, world->GetWorldCollisionModel( ),
											vec3_origin, mat3_identity );
		if ( trace.fraction >= 1 || trace.c.normal.z <= 0 || ( gameLocal.isMultiplayer && trace.fraction <= 0 ) ) {
			Free( shadows[ index ].handle );
			return;
		}
		ProjectShadow( actor, shadows[ index ], trace, yaw, radius );
	}

	void Splash( idActor &actor, const idVec3 &origin, bool foot ) {
		const idVec3 end = origin - idVec3( 0, 0, 24 );
		if ( !( gameLocal.LiquidContentsAtPoint( end, &actor ) & MASK_WATER ) ) {
			Free( wake );
			return;
		}
		const int height =
			foot ? 32 : jkx::WakeHeight( gameLocal.isMultiplayer, int( actor.GetEyePosition( ).z - origin.z ) );
		const idVec3 start = origin + idVec3( 0, 0, height );
		if ( gameLocal.Contents( &actor, start, NULL, mat3_identity, CONTENTS_SOLID | MASK_WATER, &actor ) ) {
			Free( wake );
			return;
		}
		trace_t trace;
		gameLocal.TracePoint( &actor, trace, start, end, MASK_WATER, &actor );
		if ( trace.fraction >= 1 || trace.c.normal.z <= 0 ) {
			Free( wake );
			return;
		}
		if ( gameLocal.isMultiplayer ) {
			Mark( actor, wake, trace.endpos, idVec3( 0, 0, 1 ), 0, 32, 1 );
			return;
		}
		ripple_t &pulse = ripples.Alloc( );
		pulse.handle	= -1;
		pulse.start		= gameLocal.time;
		pulse.origin	= trace.endpos;
		pulse.origin.x += 3 * random.CRandomFloat( );
		pulse.origin.y += 3 * random.CRandomFloat( );
		pulse.origin.z += 0.75f;
		pulse.normal = trace.c.normal;
		pulse.alpha	 = jkx::WakeAlpha( int( Min( 8192.0f, actor.GetPhysics( )->GetLinearVelocity( ).LengthSqr( ) ) ) );
		pulse.radius = ( foot ? 42 : 36 ) + random.RandomFloat( ) * 48;
		pulse.angle	 = random.RandomFloat( ) * 360;
		pulse.spin	 = random.CRandomFloat( ) * 6;
	}

public:
	~jkxActorContact( ) {
		for ( shadowMark_t &shadow : shadows ) {
			Free( shadow.handle );
			if ( shadow.model ) {
				renderModelManager->FreeModel( shadow.model );
			}
		}
		Free( wake );
		for ( int i = 0; i < ripples.Num( ); ++i ) {
			Free( ripples[ i ].handle );
		}
	}

	void Pause( int delta ) {
		frame = gameLocal.framenum;
		mpMatchShiftOptionalDeadline( nextWake, delta );
		for ( int i = 0; i < ripples.Num( ); ++i ) {
			ripples[ i ].start += delta;
		}
	}

	void Present( idActor &actor ) {
		if ( frame == gameLocal.framenum ) {
			return;
		}
		if ( frame == -1 ) {
			random.SetSeed( gameLocal.GetSpawnId( &actor ) );
		}
		frame							 = gameLocal.framenum;
		const jkx::gameVariant_t variant = jkx::GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer );
		const char				*kind	 = actor.spawnArgs.GetString( "npc_class" );
		const bool				 walker =
			!gameLocal.isMultiplayer && actor.IsType( jkxMount::Type ) && actor.spawnArgs.GetBool( "legacy_walker" );
		idVec3 origin = actor.GetPhysics( )->GetOrigin( );
		if ( !actor.IsType( jkxMount::Type ) ) {
			origin.z += actor.GetPhysics( )->GetBounds( )[ 0 ].z + 24;
		}
		const renderView_t *view	= gameLocal.GetLocalPlayer( )->GetRenderView( );
		const bool			inRange = variant != jkx::gameVariant_t::JK3SP || !view ||
									  ( origin - view->vieworg ).LengthSqr( ) <= Square( r_shadowRange.GetFloat( ) );
		const bool			drone	= !idStr::Icmp( kind, "remote" ) || !idStr::Icmp( kind, "seeker" );
		const int			radius =
			jkx::ActorShadowRadius( variant, actor.IsInVehicle( ), walker, !idStr::Icmp( kind, "rancor" ), drone );
		const bool dropshadow = jkx::ContactShadow( variant, cg_shadows.GetInteger( ), gameLocal.inCinematic ) &&
								inRange && radius && ShadowEligible( actor );
		if ( dropshadow ) {
			Shadow( actor, 0, origin, radius, actor.GetRenderEntity( )->axis[ 0 ].ToYaw( ) );
		} else {
			Free( shadows[ 0 ].handle );
		}
		const bool splash = gameLocal.isMultiplayer || nextWake < gameLocal.time;
		if ( walker ) {
			for ( int i = 0; i < 2; ++i ) {
				idVec3	   foot;
				const bool found = static_cast<jkxMount &>( actor ).FootPoint( i == 0, foot );
				if ( found && dropshadow ) {
					Shadow( actor, i + 1, foot + idVec3( 0, 0, 30 ), 28, 0 );
				} else {
					Free( shadows[ i + 1 ].handle );
				}
				if ( found && splash ) {
					Splash( actor, foot + idVec3( 0, 0, 22 ), true );
				}
			}
		} else if ( splash ) {
			Splash( actor, origin, false );
		}
		if ( splash && !gameLocal.isMultiplayer ) {
			// Raven debounces the attempt, even if the actor is on dry ground.
			nextWake = gameLocal.time + jkx::WakeDelay( random.RandomFloat( ) );
		}
		for ( int i = ripples.Num( ) - 1; i >= 0; --i ) {
			ripple_t   &pulse = ripples[ i ];
			const float life  = ( gameLocal.time - pulse.start ) / 1200.0f;
			if ( life >= 1 || life < 0 ) {
				Free( pulse.handle );
				ripples.RemoveIndex( i );
				continue;
			}
			Mark( actor, pulse.handle, pulse.origin, pulse.normal, pulse.angle + pulse.spin * life * 1.2f,
				  6 + ( pulse.radius - 6 ) * life, pulse.alpha * ( 1 - life ) );
		}
	}
};

void idActor::ClearActorContact( ) {
	delete actorContact;
	actorContact = NULL;
}
