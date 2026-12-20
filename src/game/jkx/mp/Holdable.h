#pragma once

namespace jkx {
constexpr int useEWebImpulse	   = 48;
constexpr int useShieldImpulse	   = 53;
constexpr int useSeekerImpulse	   = 63;
constexpr int useBactaImpulse	   = 60;
constexpr int useBinocularsImpulse = 61;
constexpr int useSentryImpulse	   = 62;

constexpr bool CanUseSentry( bool carried, bool deployed, bool alive, bool mounted ) {
	return carried && !deployed && alive && !mounted;
}

// Outcast blocks a drawn saber both on activation and during PM_Weapon.
// Academy retains the ready check but removes both saber restrictions.
constexpr bool BinocularWeaponAllowed( bool saber, bool academy ) {
	return !saber || academy;
}

constexpr bool CanUseBinoculars( bool carried, bool ready, bool saber, bool scoped, bool academy ) {
	return carried && ready && BinocularWeaponAllowed( saber, academy ) && !scoped;
}

// G_ItemUsable and ItemUse_MedPack. A rejected use keeps the holdable.
constexpr int MedPackHeal( bool carried, int health, int maximum, bool academy ) {
	if ( !carried || health <= 0 || health >= maximum ) {
		return 0;
	}
	const int amount = academy ? 25 : 100;
	return maximum - health < amount ? maximum - health : amount;
}
}
