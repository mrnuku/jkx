// Copyright (C) 2026 JKX
#include "DisruptorImpact.h"

CLASS_DECLARATION( jkxThermalShockwave, jkxDisruptorImpact )
END_CLASS

static const char *DisruptorRingProfile( jkx::impactRing_t type ) {
	switch ( type ) {
		case jkx::impactRing_t::WALL:
			return "disruptor_wall_ring";
		case jkx::impactRing_t::HIT:
			return "disruptor_hit_ring";
		case jkx::impactRing_t::MISS:
			return "disruptor_miss_ring";
		default:
			return NULL;
	}
}

void jkxDisruptorImpact::Emit( jkx::impactRing_t type, const idVec3 &position, const idVec3 &normal ) {
	const char *profile = DisruptorRingProfile( type );
	if ( gameLocal.GetMSec( ) < 1 || ( gameLocal.isMultiplayer && gameLocal.mpGame.IsGameplayFrozen( ) ) || !profile ||
		 !gameLocal.GetLocalPlayer( ) || g_perfTest_weaponNoFX.GetBool( ) ||
		 !gameLocal.FindEntityDefDict( profile, false ) ) {
		return;
	}
	idDict args;
	args.Set( "classname", profile );
	rvClientEntity *entity = NULL;
	if ( !gameLocal.SpawnClientEntityDef( args, &entity ) || !entity ) {
		return;
	}
	if ( entity->entityNumber < 0 || !entity->IsType( Type ) ) {
		entity->PostEventMS( &EV_Remove, 0 );
		return;
	}
	idVec3 point	 = position;
	idVec3 direction = normal;
	jkx::DisruptorContact( point, direction );
	if ( !direction.Normalize( ) ) {
		direction.Set( 0, 0, 1 );
	}
	const idMat3 frame = direction.ToMat3( );
	entity->SetOrigin( point );
	entity->SetAxis( idMat3( frame[ 1 ], frame[ 2 ], frame[ 0 ] ) );
	jkxDisruptorImpact *impact = static_cast<jkxDisruptorImpact *>( entity );
	impact->kind			   = type;
	impact->startTime		   = jkx::SmokeClock( gameLocal.isClient, gameLocal.time, gameLocal.realClientTime );
	impact->seed			   = impact->startTime;
	impact->Think( );
}

void jkxDisruptorImpact::Think( ) {
	const char *profile = DisruptorRingProfile( kind );
	DrawRings( profile ? gameLocal.FindEntityDefDict( profile, false ) : NULL, true, seed );
}

void jkxDisruptorImpact::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( int( kind ) );
	savefile->WriteInt( seed );
}

void jkxDisruptorImpact::Restore( idRestoreGame *savefile ) {
	int type;
	savefile->ReadInt( type );
	savefile->ReadInt( seed );
	kind = jkx::impactRing_t( type );
}
