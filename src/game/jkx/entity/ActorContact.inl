#include "ActorContact.h"

static idCVar cg_shadows( "cg_shadows", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER,
						  "Actor shadows and water wakes. Mode 1 also draws contact marks." );
static idCVar r_shadowRange( "r_shadowRange", "1000", CVAR_GAME | CVAR_ARCHIVE | CVAR_FLOAT,
							 "Academy campaign contact shadow range" );

bool idActor::CastActorShadow( ) const {
	const jkxMultiplayerPlayer *player =
		IsType( jkxMultiplayerPlayer::Type ) ? static_cast<const jkxMultiplayerPlayer *>( this ) : NULL;
	const bool cloaked =
		player ? player->Cloaked( ) : spawnArgs.GetBool( "cloaked" ) || spawnArgs.GetBool( "saboteurCloaked" );
	return jkx::ActorShadow( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ), cg_shadows.GetInteger( ),
							 cloaked, health <= 0, player && player->MindTrickHidden( ),
							 !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "sand_creature" ) );
}

class jkxActorContact {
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
	int				 shadows[ 3 ] = { -1, -1, -1 };
	int				 wake		  = -1;
	int				 nextWake	  = 0;
	int				 frame		  = -1;
	idRandom		 random;

	static void Free( int &handle ) {
		if ( handle >= 0 ) {
			gameRenderWorld->FreeEntityDef( handle );
			handle = -1;
		}
	}

	static void Mark( idActor &actor, int &handle, const idVec3 &point, const idVec3 &normal, float angle, float radius,
					  float alpha, bool shadow ) {
		const bool		  academy  = actor.GetGameTitle( ) == jkx::GAME_JK3;
		const char		 *name	   = shadow ? ( academy ? "jk3/actor/markShadow" : "jk2/actor/markShadow" )
											: ( academy ? "jk3/actor/wake" : "jk2/actor/wake" );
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
			mark.shaderParms[ i ] = shadow && !gameLocal.isMultiplayer ? 1.0f : alpha;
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

	void Shadow( idActor &actor, int index, const idVec3 &origin, int radius, float yaw ) {
		const float	   width = gameLocal.isMultiplayer ? 15.0f : 7.0f;
		const idBounds box( idVec3( -width, -width, 0 ), idVec3( width, width, 2 ) );
		trace_t		   trace;
		gameLocal.TraceBounds( &actor, trace, origin, origin - idVec3( 0, 0, 128 ), box,
							   CONTENTS_SOLID | CONTENTS_PLAYERCLIP, &actor );
		if ( trace.fraction >= 1 || trace.c.normal.z <= 0 || ( gameLocal.isMultiplayer && trace.fraction <= 0 ) ) {
			Free( shadows[ index ] );
			return;
		}
		Mark( actor, shadows[ index ], trace.endpos, trace.c.normal, yaw, radius, 1 - trace.fraction, true );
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
			Mark( actor, wake, trace.endpos, idVec3( 0, 0, 1 ), 0, 32, 1, false );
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
		for ( int &handle : shadows ) {
			Free( handle );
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
		const bool dropshadow = cg_shadows.GetInteger( ) == 1 && inRange && radius && actor.CastActorShadow( );
		if ( dropshadow ) {
			Shadow( actor, 0, origin, radius, actor.GetRenderEntity( )->axis[ 0 ].ToYaw( ) );
		} else {
			Free( shadows[ 0 ] );
		}
		const bool splash = gameLocal.isMultiplayer || nextWake < gameLocal.time;
		if ( walker ) {
			for ( int i = 0; i < 2; ++i ) {
				idVec3	   foot;
				const bool found = static_cast<jkxMount &>( actor ).FootPoint( i == 0, foot );
				if ( found && dropshadow ) {
					Shadow( actor, i + 1, foot + idVec3( 0, 0, 30 ), 28, 0 );
				} else {
					Free( shadows[ i + 1 ] );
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
				  6 + ( pulse.radius - 6 ) * life, pulse.alpha * ( 1 - life ), false );
		}
	}
};

void idActor::ClearActorContact( ) {
	delete actorContact;
	actorContact = NULL;
}
