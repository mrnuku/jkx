// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "RailMover.h"

CLASS_DECLARATION( idMover, jkxRailMover )
EVENT( EV_ReachedPos, jkxRailMover::Event_EndPass )
END_CLASS

void jkxRailMover::Spawn( ) {
	if ( jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer ) != jkx::GAME_JK3 ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	fl.neverDormant = true;
	physicsObj.SetClipMask( 0 );
	Hide( );
}

void jkxRailMover::Launch( const idVec3 &start, const idVec3 &velocity, int duration ) {
	physicsObj.SetLinearExtrapolation( EXTRAPOLATION_LINEAR, gameLocal.time, duration, start, velocity, vec3_origin );
	SetOrigin( start );
	idEntity::Show( );
}

void jkxRailMover::Event_EndPass( ) {
	// Remain beyond the track until recycled. An ordinary mover's next movement stage must not fire.
	physicsObj.SetLinearExtrapolation( EXTRAPOLATION_NONE, gameLocal.time, 0, physicsObj.GetOrigin( ), vec3_origin,
									   vec3_origin );
}
