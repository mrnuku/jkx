// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {

// Pickup_Armor uses the item quantity even when the entity overrides count.
// A full shield leaves the item available for a later touch.
constexpr int ArmorPickupAmount( int armor, int maxHealth, int quantity ) {
	if ( armor < 0 || armor >= maxHealth || quantity <= 0 ) {
		return 0;
	}
	return quantity < maxHealth - armor ? quantity : maxHealth - armor;
}

// Raven's SP DEMP2 tables differ even on the same droid. Sentries drop
// out of the multiplier list in Academy, but still have their pain reaction.
constexpr int DroidDamage( gameTitle_t title, int damage, bool groundDroid, bool probeOrInterrogator, bool sentry ) {
	if ( title == GAME_JK3 ) {
		return groundDroid || probeOrInterrogator ? damage * 7 : damage;
	}
	if ( title == GAME_JK2 ) {
		if ( groundDroid ) {
			return damage * 2;
		}
		if ( probeOrInterrogator || sentry ) {
			return damage * 5;
		}
	}
	return damage;
}

constexpr int HazardDamageJK3( int damage, bool saber, bool corrosive, bool noProtection ) {
	if ( noProtection || damage <= 0 ) {
		return damage;
	}
	if ( corrosive ) {
		return 0;
	}
	return saber ? damage / 10 : damage;
}
} // namespace jkx
