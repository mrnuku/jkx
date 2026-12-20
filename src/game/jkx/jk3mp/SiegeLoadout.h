#pragma once

namespace jkx {
// BG_SiegeCheckClassLegality falls back to the first class in this team's
// theme. The slot is one-based, matching the classN entries in the team file.
constexpr int SiegeClassSlot( int count, int requested, bool spectator ) {
	if ( spectator || count < 1 || count > 16 ) {
		return 0;
	}
	return requested > 0 && requested <= count ? requested : 1;
}

struct siegeHoldables_t {
	bool seeker;
	bool shield;
	bool medpac;
	bool binoculars;
	bool sentry;
	bool eweb;
};

// HoldableTable bits are retail ordinals. HI_MEDPAC_BIG has a separate
// heal amount and cannot be granted as a regular medpac.
constexpr siegeHoldables_t SiegeHoldables( int mask ) {
	return { ( mask & ( 1 << 1 ) ) != 0, ( mask & ( 1 << 2 ) ) != 0, ( mask & ( 1 << 3 ) ) != 0,
			 ( mask & ( 1 << 5 ) ) != 0, ( mask & ( 1 << 6 ) ) != 0, ( mask & ( 1 << 10 ) ) != 0 };
}
} // namespace jkx
