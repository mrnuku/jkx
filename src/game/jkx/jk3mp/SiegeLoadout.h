// Copyright (C) 2026 JKX
#pragma once
#include "../mp/PlayerDefinition.h"

namespace jkx {
// ClientSpawn falls back to ordinary health for a zero starthealth.
// The class always owns startarmor, including an explicit zero.
constexpr spawnVitalsMP_t SiegeSpawnVitalsJK3MP( spawnVitalsMP_t ordinary, int startHealth, int startArmor ) {
	return { startHealth > 0 ? startHealth : ordinary.health, startArmor };
}

// BG_SiegeCheckClassLegality falls back to the first class in this team's
// theme. The slot is one-based, matching the classN entries in the team file.
constexpr int SiegeClassSlot( int count, int requested, bool spectator ) {
	if ( spectator || count < 1 || count > 16 ) {
		return 0;
	}
	return requested > 0 && requested <= count ? requested : 1;
}

// A class command needs an exact match, unlike the default class chosen at spawn.
constexpr int SiegeRequestedSideJK3MP( int first, int second ) {
	return first ? 1 : second ? 2 : 0;
}

constexpr bool SiegeClassDeathJK3MP( bool startedSpectating, bool spectating, int health ) {
	return !startedSpectating && !spectating && health > 0;
}

struct siegeHoldables_t {
	bool seeker;
	bool shield;
	bool medpac;
	bool binoculars;
	bool sentry;
	bool eweb;
	bool medpacBig;
	bool jetpack;
	bool healthDispenser;
	bool ammoDispenser;
	bool cloak;
};

// HoldableTable bits are retail ordinals. HI_MEDPAC_BIG has a separate
// heal amount and cannot be granted as a regular medpac.
constexpr siegeHoldables_t SiegeHoldables( int mask ) {
	return { ( mask & ( 1 << 1 ) ) != 0, ( mask & ( 1 << 2 ) ) != 0, ( mask & ( 1 << 3 ) ) != 0,
			 ( mask & ( 1 << 5 ) ) != 0, ( mask & ( 1 << 6 ) ) != 0, ( mask & ( 1 << 10 ) ) != 0,
			 ( mask & ( 1 << 4 ) ) != 0, ( mask & ( 1 << 7 ) ) != 0, ( mask & ( 1 << 8 ) ) != 0,
			 ( mask & ( 1 << 9 ) ) != 0, ( mask & ( 1 << 11 ) ) != 0 };
}
} // namespace jkx
