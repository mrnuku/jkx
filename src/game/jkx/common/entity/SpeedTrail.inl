// Copyright (C) 2026 JKX
#include "../../entity/SpeedTrail.h"

class jkxSpeedTrail {
	struct image_t {
		int			   handle = -1;
		int			   time	  = 0;
		idVec3		   origin;
		idMat3		   axis;
		idVec3		   tint;
		idBounds	   bounds;
		idRenderModel *model = NULL;
	};

	idList<image_t>		 images;
	idRenderModel		*pose	   = NULL;
	const idRenderModel *source	   = NULL;
	const idDeclSkin	*skin	   = NULL;
	int					 frame	   = -1;
	int					 lastImage = -1;
	int					 previous  = 0;
	idVec3				 history[ 2 ];
	bool				 useTint = false;

	static void Release( image_t &image ) {
		if ( image.handle >= 0 ) {
			gameRenderWorld->FreeEntityDef( image.handle );
			image.handle = -1;
		}
	}

	void Capture( image_t &image, const renderEntity_t &body ) {
		Release( image );
		image.origin = body.origin;
		image.bounds = body.bounds;
		image.tint.Set( body.shaderParms[ 0 ], body.shaderParms[ 1 ], body.shaderParms[ 2 ] );
		if ( !useTint || image.tint == vec3_origin ) {
			image.tint.Set( 1, 1, 1 );
		}
		image.axis	 = body.axis;
		image.time	 = gameLocal.time;
		if ( !image.model ) {
			image.model = renderModelManager->AllocModel( );
		}
		image.model->InitEmpty( "_speedTrail" );
		for ( int i = 0; i < pose->NumBaseSurfaces( ); ++i ) {
			const modelSurface_t &surface = *pose->Surface( i );
			if ( !surface.geometry || !surface.geometry->numIndexes || !surface.geometry->verts ||
				 !surface.geometry->indexes || !surface.shader ) {
				continue;
			}
			const idMaterial *shader = skin ? skin->RemapShaderBySkin( surface.shader ) : surface.shader;
			if ( !shader || !shader->IsDrawn( ) ) {
				continue;
			}
			const idMaterial *ghost = declManager->FindMaterial( va( "%s_speed", shader->GetName( ) ), false );
			if ( !ghost ) {
				continue;
			}
			const srfTriangles_t &mesh		  = *surface.geometry;
			modelSurface_t		  part		  = { };
			part.id							  = image.model->NumSurfaces( );
			part.shader						  = ghost;
			part.geometry					  = image.model->AllocSurfaceTriangles( mesh.numVerts, mesh.numIndexes );
			part.geometry->numVerts			  = mesh.numVerts;
			part.geometry->numIndexes		  = mesh.numIndexes;
			part.geometry->bounds			  = mesh.bounds;
			part.geometry->tangentsCalculated = mesh.tangentsCalculated;
			memcpy( part.geometry->verts, mesh.verts, mesh.numVerts * sizeof( *mesh.verts ) );
			memcpy( part.geometry->indexes, mesh.indexes, mesh.numIndexes * sizeof( *mesh.indexes ) );
			image.model->AddSurface( part );
		}
	}

	static void Draw( image_t &image, const renderEntity_t &body, float fade, int alpha ) {
		if ( !image.model || !image.model->NumSurfaces( ) || fade <= 0 ) {
			Release( image );
			return;
		}
		renderEntity_t ghost		  = { };
		ghost.entityNum				  = body.entityNum;
		ghost.hModel				  = image.model;
		ghost.origin				  = image.origin;
		ghost.axis					  = image.axis;
		ghost.noShadow				  = true;
		ghost.suppressSurfaceInViewID = body.suppressSurfaceInViewID;
		ghost.bounds				  = image.bounds;
		for ( int i = 0; i < 3; ++i ) {
			ghost.shaderParms[ i ] = jkx::SpeedChannel( image.tint[ i ], fade );
		}
		ghost.shaderParms[ SHADERPARM_ALPHA ] = int( alpha * fade ) / 255.0f;
		ghost.shaderParms[ 4 ]				  = jkx::SpeedChannel( 1, fade );
		if ( image.handle < 0 ) {
			image.handle = gameRenderWorld->AddEntityDef( &ghost );
		} else {
			gameRenderWorld->UpdateEntityDef( image.handle, &ghost );
		}
	}

public:
	~jkxSpeedTrail( ) {
		for ( int i = 0; i < images.Num( ); ++i ) {
			image_t &image = images[ i ];
			Release( image );
			if ( image.model ) {
				renderModelManager->FreeModel( image.model );
			}
		}
		delete pose;
	}

	bool Update( idActor &actor, bool emit ) {
		const renderEntity_t &body = *actor.GetRenderEntity( );
		if ( !body.hModel || !body.joints || ( source && ( source != body.hModel || skin != body.customSkin ) ) ) {
			return false;
		}
		if ( frame == gameLocal.framenum ) {
			return true;
		}
		frame  = gameLocal.framenum;
		source = body.hModel;
		skin   = body.customSkin;
		useTint = gameLocal.isMultiplayer || actor.GetGameTitle( ) == jkx::GAME_JK3;
		if ( emit ) {
			pose = body.hModel->InstantiateDynamicModel( &body, NULL, pose );
			if ( !pose ) {
				return false;
			}
		}
		if ( gameLocal.isMultiplayer ) {
			if ( !emit ) {
				return false;
			}
			// Outcast keeps the previous refEntities. Academy stores positions
			// only and applies both offsets to the current pose.
			const bool historyPose = actor.GetGameTitle( ) == jkx::GAME_JK2;
			while ( images.Num( ) < 3 ) {
				images.Append( image_t( ) );
			}
			const int spacing = jkx::SpeedSpacingMP( actor.GetPhysics( )->GetLinearVelocity( ).Length( ) );
			idVec3	  point	  = body.origin;
			idVec3	  first	  = point;
			for ( int i = 0; i < previous; ++i ) {
				idVec3 delta = history[ i ] - point;
				delta.Normalize( );
				point += delta * spacing;
				if ( !historyPose ) {
					Capture( images[ i ], body );
				}
				images[ i ].origin = point;
				Draw( images[ i ], body, 1, i ? 50 : 100 );
				if ( !i ) {
					first = point;
				}
			}
			if ( historyPose ) {
				const image_t next = images[ 2 ];
				images[ 2 ]		   = images[ 1 ];
				images[ 1 ]		   = images[ 0 ];
				images[ 0 ]		   = next;
				Capture( images[ 0 ], body );
			}
			history[ 1 ] = first;
			history[ 0 ] = body.origin;
			previous	 = Min( previous + 1, 2 );
			return true;
		}
		// Both campaigns freeze each pose for 75 ms. Academy includes the leap start
		// and attack but not the landing. Let existing images finish fading.
		bool alive = false;
		for ( int i = 0; i < images.Num( ); ++i ) {
			image_t	   &image = images[ i ];
			const float fade  = jkx::SpeedFadeSP( gameLocal.time - image.time );
			Draw( image, body, fade, 50 );
			alive |= fade > 0;
		}
		if ( emit && lastImage != gameLocal.time ) {
			lastImage = gameLocal.time;
			int slot  = 0;
			while ( slot < images.Num( ) && jkx::SpeedFadeSP( gameLocal.time - images[ slot ].time ) > 0 ) {
				++slot;
			}
			if ( slot == images.Num( ) ) {
				images.Append( image_t( ) );
			}
			Capture( images[ slot ], body );
			Draw( images[ slot ], body, 1, 50 );
		}
		return emit || alive;
	}
};

void idActor::ClearSpeedTrail( ) {
	delete speedTrail;
	speedTrail = NULL;
}

void idActor::PresentSpeedTrail( ) {
	const idPlayer *viewer = gameLocal.GetLocalPlayer( );
	if ( !viewer || ( GetGameTitle( ) != jkx::GAME_JK3 && GetGameTitle( ) != jkx::GAME_JK2 ) || health <= 0 ||
		 IsHidden( ) || disintegration || fl.networkStale || viewer->GetInstance( ) != GetInstance( ) ||
		 modelDefHandle < 0 || !cvarSystem->GetCVarBool( "cg_speedTrail" ) ) {
		if ( speedTrail ) {
			ClearSpeedTrail( );
		}
		return;
	}
	const jkxMultiplayerPlayer *arena =
		IsType( jkxMultiplayerPlayer::Type ) ? static_cast<const jkxMultiplayerPlayer *>( this ) : NULL;
	const bool concealed = arena ? arena->MindTrickHidden( ) || arena->Cloaked( ) || arena->spectating
								 : spawnArgs.GetBool( "cloaked" ) || spawnArgs.GetBool( "saboteurCloaked" );
	const bool first	 = viewer == this && !pm_thirdPerson.GetBool( ) && pm_modelView.GetInteger( ) != 1;
	if ( concealed || first ) {
		ClearSpeedTrail( );
		return;
	}
	const bool active =
		arena ? arena->ForceSpeedActive( gameLocal.time ) : gameLocal.time < spawnArgs.GetInt( "force_speed_until" );
	const char *pose =
		gameLocal.isMultiplayer ? NULL : GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	const bool leap = pose && ( !idStr::Icmp( pose, "BOTH_FORCELONGLEAP_START" ) ||
								!idStr::Icmp( pose, "BOTH_FORCELONGLEAP_ATTACK" ) );
	const bool emit =
		jkx::SpeedImage( GetGameTitle( ) == jkx::GAME_JK3, gameLocal.isMultiplayer, active, leap, concealed, first );
	if ( !speedTrail && emit ) {
		speedTrail = new jkxSpeedTrail;
	}
	if ( speedTrail && !speedTrail->Update( *this, emit ) ) {
		ClearSpeedTrail( );
	}
}
