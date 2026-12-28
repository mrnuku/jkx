// Copyright (C) 2026 JKX
#pragma once
#include "ForceLoadout.h"

namespace jkx {
// Outcast HolocronUpdate and JediMasterUpdate. Academy disables both
// game types in G_InitGame; its enabled OpenJK versions share these ranks.
constexpr int HolocronRankMP( int power, int mask, bool saberOnly ) {
	using fp = forceLoadout_t;
	if ( mask & ( 1 << power ) ) {
		return 3;
	}
	return power == fp::Levitation || power == fp::SaberOffense || ( saberOnly && power == fp::SaberDefense ) ? 1 : 0;
}

constexpr int MasterRankMP( int power, bool master ) {
	using fp = forceLoadout_t;
	if ( !master ) {
		return power == fp::Levitation ? 1 : 0;
	}
	// No other player has Force attacks to absorb or drain. Level three
	// mind trick would hide the objective from everyone without Sight.
	if ( power == fp::TeamHeal || power == fp::TeamForce || power == fp::Absorb || power == fp::Drain ) {
		return 0;
	}
	return power == fp::Telepathy ? 2 : 3;
}

constexpr bool SelectHolocronMP( int power, bool active ) {
	return !active && power >= 0 && power <= forceLoadout_t::See && power != forceLoadout_t::Levitation;
}

constexpr int HolocronPulseMP( int mask ) {
	int count = 0;
	for ( int i = 0; i < forceLoadout_t::Count; ++i ) {
		count += ( mask >> i ) & 1;
	}
	// WP_ForcePowerRegenerate interprets zero as the normal one-point pulse.
	return count ? count : 1;
}
}
