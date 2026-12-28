// Copyright (C) 2026 JKX
#pragma once
#include "../../mp/Enhancement.h"
#include "../../mp/ForceDodge.h"
#include "../../mp/HeldForce.h"
#include "../../mp/ForcePowers.h"

namespace jkx {
// bg_pmove forcePowerNeeded is the availability test. The individual
// casts can still refuse a request (Drain and Lightning require 25).
constexpr int JediPowerCostJK3MP( int power, int rank ) {
	if ( rank < 1 || rank > 3 ) {
		return 0;
	}
	switch ( power ) {
		case forceLoadout_t::Heal:
			return ForceHealCost( true, rank );
		case forceLoadout_t::Grip:
			return GripReserveMP( rank );
		case forceLoadout_t::Push:
		case forceLoadout_t::Pull:
		case forceLoadout_t::Drain:
		case forceLoadout_t::SaberThrow:
			return 20;
		case forceLoadout_t::Lightning:
			return 1;
		case forceLoadout_t::Protect:
		case forceLoadout_t::Absorb:
			return EnhancementCostMP( power, rank );
		case forceLoadout_t::Rage:
		case forceLoadout_t::Speed:
			return 50;
		default:
			return 0;
	}
}

constexpr bool JediPowerReserveJK3MP( int power, int rank, int energy, int overrideCost, int disabled,
									  bool active = false ) {
	const int cost = JediPowerCostJK3MP( power, rank );
	// WP_ForcePowerAvailable allows a live channel to be selected again
	// even below its initial reserve. Starting a new cast remains separate.
	return cost && !( disabled & ( 1 << power ) ) && ( active || energy >= ( overrideCost > 0 ? overrideCost : cost ) );
}

// NPC_stats accepts ranks through five. Seeing requires an active
// power, whereas the Speed check uses the raw rank for its 1..7 roll.
constexpr bool JediRifleDodgeJK3MP( int mode, bool grounded, bool busy, bool seeing, int sightRank, bool active,
									int speedRank, int energy ) {
	return CanDodgeMP( mode, grounded, busy, seeing && sightRank >= 3 ? 3 : 0, active || seeing, speedRank, energy );
}

constexpr bool JediDodgeRollJK3MP( int speedRank, int roll ) {
	return roll <= speedRank;
}

constexpr bool JediContinueGripJK3MP( int rank, bool same, int now, int end, float distance, float dot, bool clear ) {
	return same && rank > 0 && now <= end && KeepGrip( true, rank, distance, dot, clear );
}
}
