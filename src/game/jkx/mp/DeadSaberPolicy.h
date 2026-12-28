// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr int DEAD_SABER_LIFETIME = 4000;
constexpr int DEAD_SABER_LEAD	  = 50;
constexpr int DEAD_SABER_BOUNCES  = 12;

enum class deadSaberAction_t {
	Keep,
	Drop,
	Return,
	Clear
};

// saberFirstThrown and saberBackToOwner need the original owner for
// Academy's custom hilt. Outcast can still spawn its fixed model.
constexpr deadSaberAction_t DeadSaberActionMP( bool academy, bool active, bool disconnected, bool dead, bool spectator,
											   bool offense, bool canThrow ) {
	if ( !active ) {
		return deadSaberAction_t::Keep;
	}
	if ( disconnected ) {
		return academy ? deadSaberAction_t::Clear : deadSaberAction_t::Drop;
	}
	if ( spectator || dead || !offense ) {
		return deadSaberAction_t::Drop;
	}
	// Losing the throw rank cuts Outcast's flight short. Academy's
	// outbound distance limit becomes zero and the blade comes back.
	if ( !canThrow ) {
		return academy ? deadSaberAction_t::Return : deadSaberAction_t::Drop;
	}
	return deadSaberAction_t::Keep;
}

constexpr bool DeadSaberReboundsMP( int bounces, bool damageable, bool forceField ) {
	return bounces > 0 && ( !damageable || forceField );
}

// Raven lets a defender charge forward at full strength. Rising and
// backpedalling together still cost only one rank in G_MissileImpact.
constexpr int DeadSaberDefenseMP( int rank, float verticalSpeed, int forward ) {
	return rank > 0 && ( verticalSpeed > 0 || forward < 0 ) ? rank - 1 : rank;
}

constexpr float DeadSaberHalfHeightMP( bool academy ) {
	return academy ? 1.5f : 3.0f;
}

constexpr bool DeadSaberExpiredMP( int now, int expire ) {
	return now > expire;
}
} // namespace jkx
