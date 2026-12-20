#pragma once

#include "Pickup.h"
#include "../GameVariant.h"

namespace jkx {
// Both original player_die paths return the flag on an explicit suicide,
// not on every self-inflicted kill. Falls and no-drop volumes also return it.
constexpr bool ReturnFlagOnDeath( gameVariant_t variant, bool suicide, bool falling, bool noDrop ) {
	return ( variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP ) && ( suicide || falling || noDrop );
}

constexpr bool DroppableWeapon( int slot ) {
	return slot == 1 || ( slot >= 3 && slot <= 11 );
}

// TossClientWeapon uses the same item-table quantity as a placed weapon.
constexpr int TossQuantity( int slot ) {
	return DroppableWeapon( slot ) ? ArenaPickupQuantity( slot ) : 0;
}

// G_RunItem clears the previous owner's restriction after its deadline.
constexpr bool CanGrabToss( int owner, int player, int until, int now ) {
	return owner != player || now > until;
}

constexpr bool RemoveOnToss( int slot, int remaining ) {
	return TossQuantity( slot ) && slot != 11 && ( ( slot != 9 && slot != 10 ) || remaining == 0 );
}

// TossClientItems checks the newly picked-up weapon during the pistol
// putaway, before the next weapon has become the visible one.
constexpr int DeathDropSlot( int current, int requested, bool lowering, int owned ) {
	if ( current == 0 && lowering ) {
		if ( !DroppableWeapon( requested ) || !( owned & ( 1 << requested ) ) ) {
			return 0;
		}
		return requested;
	}
	return DroppableWeapon( current ) ? current : 0;
}

constexpr int DeathPowerupSeconds( int until, int now, bool teamDeathmatch ) {
	if ( teamDeathmatch || until <= now ) {
		return 0;
	}
	const int seconds = ( until - now ) / 1000;
	return seconds > 0 ? seconds : 1;
}

// Academy rejects another explosive weapon at the corresponding ammo cap.
// Ordinary dropped guns can still be scavenged at full reserve in both games.
constexpr bool CanGrabDroppedWeapon( bool academy, int slot, int reserve, int maximum ) {
	return !academy || slot < 9 || slot > 11 || reserve < maximum;
}
} // namespace jkx
