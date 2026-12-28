// Copyright (C) 2026 JKX
#pragma once

#include "../movement/Impact.h"
#include "../movement/Trajectory.h"

namespace jkx {
// BG_EvaluateTrajectory uses DEFAULT_GRAVITY for TR_GRAVITY in both
// arenas. Local gravity only controls the G_RunObject response.
constexpr float objectGravityMP = 800.0f;

// LaunchItem, alternate repeater shots and flechette grenades start in
// TR_GRAVITY. Flechette shrapnel switches only after the first reflection.
template<class Vector> inline Vector TrajectoryGravity( gameVariant_t variant, const Vector &nativeGravity ) {
	if ( variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP ) {
		return Vector{ 0.0f, 0.0f, -objectGravityMP };
	}
	return nativeGravity;
}

// CreateLaserTrap schedules the first TrapThink after 50 ms. G_RunObject
// overwrites its next deadline with FRAMETIME, even for an empty sweep.
constexpr int MineThinkDelayMP( bool first ) {
	return first ? 50 : 100;
}

constexpr bool MineThinkDueMP( int now, int deadline ) {
	return deadline > 0 && now >= deadline;
}

// DoImpact uses the object's unassigned mass (one). Raven Academy
// initializes easyBreakBrush true even for solid targets. Both releases
// give client zero the higher threshold, unlike later OpenJK Academy.
constexpr float MineImpactMP( gameVariant_t variant, float speed, float dot, bool water, int target, int material ) {
	if ( variant != gameVariant_t::JK2MP && variant != gameVariant_t::JK3MP ) {
		return 0.0f;
	}
	const bool	easyBreakBrush = variant == gameVariant_t::JK3MP || material >= 1;
	const float magnitude	   = speed / 10.0f;
	const float force		   = ImpactForce( variant, easyBreakBrush ? magnitude * 2.0f : magnitude, dot, water );
	return force >= ( target == 0 ? 10.0f : 1.0f ) ? force : 0.0f;
}

constexpr bool ThermalSupportMP( gameVariant_t variant, bool alternate, bool stationary, int frame ) {
	return ( variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP ) && !alternate && stationary &&
		   frame > 0;
}

constexpr float ObjectTravelMP( float lift, float elapsed ) {
	return lift * elapsed - 0.5f * objectGravityMP * elapsed * elapsed;
}

constexpr bool ObjectStopsMP( float gravity, float fraction, float normalZ ) {
	return gravity > 0.0f && fraction < 1.0f && normalZ >= 0.7f;
}
}
