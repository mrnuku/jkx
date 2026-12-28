// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// WPN_AmmoLowCnt ignores invalid fields. Academy permits higher thresholds
// for weapons such as the concussion rifle.
constexpr int AmmoLowCountSP( bool academy, int count ) {
	return count >= 0 && count <= ( academy ? 200 : 100 ) ? count : 0;
}

// CG_CheckAmmo leaves the previous warning alone while no weapon is selected.
// Q4 represents an unlimited reserve with a negative count.
constexpr int CheckAmmoSP( int previous, bool selected, int total, int ammoLow ) {
	if ( !selected ) {
		return previous;
	}
	if ( total < 0 || total > ammoLow ) {
		return 0;
	}
	return total == 0 ? 2 : 1;
}

constexpr bool AmmoWarningSoundSP( int previous, int current ) {
	return current != 0 && current != previous;
}

// CG_DrawAmmoWarning checks the equipped weapon, even during a switch.
// Low ammo is audible. Only an empty reserve draws the message.
constexpr bool DrawAmmoWarningSP( int warning, bool equippedUsesAmmo, bool enabled ) {
	return enabled && equippedUsesAmmo && warning == 2;
}
}
