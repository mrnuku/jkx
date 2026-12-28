// Copyright (C) 2026 JKX
#pragma once

#include "Pickup.h"
#include "../GameVariant.h"

namespace jkx {
// Both original player_die paths return the flag on an explicit suicide,
// not on every self-inflicted kill. Falls and no-drop volumes also return it.
constexpr bool ReturnFlagOnDeath( gameVariant_t variant, bool suicide, bool falling, bool noDrop ) {
	return ( variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP ) && ( suicide || falling || noDrop );
}

constexpr bool DroppableWeapon( int slot, bool academy = false ) {
	return slot == 1 || ( slot >= 3 && slot <= 11 ) || ( academy && ( slot == 13 || slot == 14 ) );
}

// TossClientWeapon uses the same item-table quantity as a placed weapon.
constexpr int TossQuantity( int slot, bool academy = false ) {
	return DroppableWeapon( slot, academy ) ? ArenaPickupQuantity( slot, academy ) : 0;
}

constexpr int TossCount( int slot, int reserve, bool siege, bool academy = false ) {
	const int quantity = TossQuantity( slot, academy );
	return siege || reserve <= 0 ? 0 : ( reserve < quantity ? reserve : quantity );
}

// LaunchItem compares the item tag directly to weapon numbers even for
// powerups. Force Boon (tag 14) therefore lies like a det pack only in Academy.
constexpr int LaunchPitch( int slot, bool academy ) {
	return slot == 10 || slot == 11 || ( !slot && academy ) ? -90 : 0;
}

constexpr int LaunchRoll( int slot, bool academy ) {
	return slot == 4 || slot == 11 || slot == 9 || ( !slot && academy ) ? 0 : -90;
}

// Academy picks the lowest nonzero retail weapon number before EV_NOAMMO.
// The first ordinal is the stun baton; JKX slot zero is the pistol.
constexpr int FirstWeaponJK3MP( int owned ) {
	constexpr int slots[] = { 15, 12, 2, 0, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 14, 13 };
	for ( int slot : slots ) {
		if ( owned & ( 1 << slot ) ) {
			return slot;
		}
	}
	return -1;
}

constexpr int PowerupDeadlineMP( int now, int until, int seconds ) {
	// Pickup_Powerup synchronizes newly acquired powers to whole seconds.
	const long long deadline = ( until > 0 && until >= now ? until : now - now % 1000 ) + seconds * 1000LL;
	return deadline > 2147483647 ? 2147483647 : deadline <= 0 ? 0 : int( deadline );
}

// G_RunItem clears the previous owner's restriction after its deadline.
constexpr bool CanGrabToss( int owner, int player, int until, int now ) {
	return owner != player || now > until;
}

constexpr bool RemoveOnToss( int slot, int remaining, bool academy = false ) {
	return TossQuantity( slot, academy ) && slot != 11 && ( ( slot != 9 && slot != 10 ) || remaining == 0 );
}

// TossClientItems checks the newly picked-up weapon during the pistol
// putaway, before the next weapon has become the visible one.
constexpr int DeathDropSlot( int current, int requested, bool lowering, int owned, bool academy = false ) {
	if ( current == 0 && lowering ) {
		if ( !DroppableWeapon( requested, academy ) || !( owned & ( 1 << requested ) ) ) {
			return 0;
		}
		return requested;
	}
	return DroppableWeapon( current, academy ) ? current : 0;
}

constexpr int DeathPowerupSeconds( int until, int now, bool teamDeathmatch ) {
	if ( teamDeathmatch || until <= now ) {
		return 0;
	}
	const int seconds = ( until - now ) / 1000;
	return seconds > 0 ? seconds : 1;
}

} // namespace jkx
