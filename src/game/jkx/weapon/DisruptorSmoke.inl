// Copyright (C) 2026 JKX
#include "Disruptor.h"
#include "DisruptorSmoke.h"
#include "ThermalShockwave.h"
#include "../common/entity/PortalAim.h"

CLASS_DECLARATION( rvClientEntity, jkxDisruptorSmoke )
END_CLASS

void jkx::DisruptorContact( idVec3 &point, idVec3 &normal ) {
	// G_TempEntity truncates coordinates, including negative values. Campaign
	// events carry pos1 directly, arena events use DirToByte and ByteToDir.
	point.SnapInt( );
	if ( gameLocal.isMultiplayer ) {
		const portalDirection_t axis = PortalByteToDir( PortalDirToByte( normal.x, normal.y, normal.z ) );
		normal.Set( axis.x, axis.y, axis.z );
	}
}

void jkxDisruptorSmoke::Emit( const idVec3 &point, const idVec3 &normal ) {
	if ( !gameLocal.GetLocalPlayer( ) || g_perfTest_weaponNoFX.GetBool( ) || gameLocal.GetMSec( ) < 1 ||
		 ( gameLocal.isMultiplayer && gameLocal.mpGame.IsGameplayFrozen( ) ) ||
		 !gameLocal.FindEntityDefDict( "disruptor_smoke", false ) ) {
		return;
	}
	idDict args;
	args.Set( "classname", "disruptor_smoke" );
	rvClientEntity *entity = NULL;
	if ( !gameLocal.SpawnClientEntityDef( args, &entity ) || !entity ) {
		return;
	}
	if ( entity->entityNumber < 0 || !entity->IsType( jkxDisruptorSmoke::Type ) ) {
		entity->PostEventMS( &EV_Remove, 0 );
		return;
	}
	idVec3 contact	 = point;
	idVec3 direction = normal;
	jkx::DisruptorContact( contact, direction );
	entity->SetOrigin( contact );
	entity->SetAxis( direction.ToMat3( ) );
	// ClientHitScan can receive a remote event while the local command
	// clock is rewound. Its effect starts on the presentation clock.
	static_cast<jkxDisruptorSmoke *>( entity )->startTime =
		jkx::SmokeClock( gameLocal.isClient, gameLocal.time, gameLocal.realClientTime );
}

void jkxDisruptorSmoke::PauseMP( int milliseconds ) {
	if ( milliseconds <= 0 || !gameLocal.GetLocalPlayer( ) ) {
		return;
	}
	// Client entities do not receive ThinkMatchPaused. Shift their start
	// times once per frozen frame, in step with the paused match events.
	for ( rvClientEntity *entity = gameLocal.clientSpawnedEntities.Next( ); entity;
		  entity				 = entity->spawnNode.Next( ) ) {
		if ( entity->IsType( jkxDisruptorSmoke::Type ) ) {
			static_cast<jkxDisruptorSmoke *>( entity )->startTime += milliseconds;
		} else if ( entity->IsType( jkxThermalShockwave::Type ) ) {
			static_cast<jkxThermalShockwave *>( entity )->ShiftRingStart( milliseconds );
		}
	}
}

void jkxDisruptorSmoke::Save( idSaveGame *savefile ) const {
	// The client entity already saves the contact and its surface frame.
	savefile->WriteInt( startTime );
}

void jkxDisruptorSmoke::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( startTime );
}

void jkxDisruptorSmoke::FreeEntityDef( ) {
	if ( handle != -1 ) {
		gameRenderWorld->FreeEntityDef( handle );
		handle = -1;
	}
}

jkxDisruptorSmoke::~jkxDisruptorSmoke( ) {
	FreeEntityDef( );
	if ( model ) {
		renderModelManager->FreeModel( model );
	}
}

void jkxDisruptorSmoke::Think( ) {
	const int age = jkx::SmokeClock( gameLocal.isClient, gameLocal.time, gameLocal.realClientTime ) - startTime;
	const renderView_t *view = gameLocal.GetLocalPlayer( ) ? gameLocal.GetLocalPlayer( )->GetRenderView( ) : NULL;
	if ( jkx::SmokeExpired( age ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	if ( !view || age < 0 ) {
		FreeEntityDef( );
		return;
	}
	const idVec3 &normal  = GetAxis( )[ 0 ];
	const idVec3  eye	  = view->vieworg - GetOrigin( );
	const idVec3 &forward = view->viewaxis[ 0 ];
	if ( jkx::SmokeCulled( gameLocal.isMultiplayer, -( forward * eye ), forward * normal, forward.z ) ) {
		FreeEntityDef( );
		return;
	}
	const idMaterial *material = declManager->FindMaterial( "jkx/disruptor/smoke", false );
	if ( !material ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	if ( !model ) {
		model = renderModelManager->AllocModel( );
	}
	model->InitEmpty( "_disruptor_smoke" );
	constexpr int	steps	 = jkx::DISRUPTOR_SMOKE_SEGMENTS;
	srfTriangles_t *mesh	 = model->AllocSurfaceTriangles( 2 * ( steps + 1 ), 6 * steps );
	mesh->numVerts			 = 2 * ( steps + 1 );
	mesh->numIndexes		 = 6 * steps;
	mesh->tangentsCalculated = true;
	mesh->bounds.Clear( );
	// FX_ALPHA_WAVE modulates RGB for additive art without FX_USE_ALPHA.
	const float wave	 = idMath::Cos( age * ( 0.0005f * idMath::PI ) );
	idVec3		previous = vec3_origin;
	glIndex_t  *indices	 = mesh->indexes;
	for ( int i = 1; i <= steps; ++i ) {
		const float	 t = float( i ) / steps;
		const idVec3 point( jkx::DisruptorSmokeOffset( normal.x, 0, t ), jkx::DisruptorSmokeOffset( normal.y, 0, t ),
							jkx::DisruptorSmokeOffset( normal.z, 1, t ) );
		idVec3		 side = ( point - previous ).Cross( point - eye );
		side.Normalize( );
		// Glue the start of each segment to the previous pair of vertices.
		for ( int row = i == 1 ? 0 : i; row <= i; ++row ) {
			const float v	   = float( row ) / steps;
			const float energy = jkx::DisruptorSmokeColor( wave, v );
			for ( int edge = 0; edge < 2; ++edge ) {
				idDrawVert &vertex = mesh->verts[ row * 2 + edge ];
				vertex.Clear( );
				vertex.st.Set( float( edge ), v );
				vertex.xyz = ( row ? point : previous ) + side * ( edge ? 3.0f : -3.0f );
				vertex.SetColor( PackColor( idVec4( energy, energy, energy, row ? 1.0f : 0.0f ) ) );
				mesh->bounds.AddPoint( vertex.xyz );
			}
		}
		const int first = 2 * ( i - 1 );
		*indices++		= first;
		*indices++		= first + 1;
		*indices++		= first + 3;
		*indices++		= first;
		*indices++		= first + 3;
		*indices++		= first + 2;
		previous		= point;
	}
	modelSurface_t surface = { };
	surface.geometry	   = mesh;
	surface.shader		   = material;
	model->AddSurface( surface );
	renderEntity_t ribbon = { };
	ribbon.origin		  = GetOrigin( );
	ribbon.axis			  = mat3_identity;
	ribbon.bounds		  = mesh->bounds.Expand( 1.0f );
	ribbon.hModel		  = model;
	ribbon.noShadow		  = true;
	ribbon.forceUpdate	  = true;
	if ( handle == -1 ) {
		handle = gameRenderWorld->AddEntityDef( &ribbon );
	} else {
		gameRenderWorld->UpdateEntityDef( handle, &ribbon );
	}
}
