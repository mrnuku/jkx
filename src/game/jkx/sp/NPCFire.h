#pragma once

#include "../GameVariant.h"

namespace jkx {
// A scripted move can keep its existing opponent with LOOK disabled.
// Preserve the script's destination and never seek a new opponent then.
constexpr bool NavGoalFireSP( bool hasGoal, bool done, bool reached, bool hasEnemy, bool look ) {
	return hasGoal && !done && !reached && ( hasEnemy || look );
}

// NPC_BSCinematic sends ordinary scripted fire through WeaponThink, too.
// The Academy no-animation path calls FireWeapon directly, bypassing PM_Weapon.
constexpr bool NPCWeaponThink( bool controlled, bool mounted, bool scripted, bool forceFire ) {
	return !controlled && !mounted && ( !scripted || forceFire );
}

// Raven's NPC_combat.cpp tops up a low reserve before requesting a shot.
// Academy tests the primary cost first, even when requesting alternate fire.
constexpr int NPCRefillAmmo( gameVariant_t variant, int ammo, int maximum, int primary, int alternate ) {
	if ( ammo < 0 ) {
		return ammo;
	}
	// NPC_SetWeapons and Q3_SetWeapon can leave a reserve above the
	// ceiling. Only an actual Add_Ammo call clamps it back to ammoMax.
	int amount = 0;
	if ( variant == gameVariant_t::JK2SP && ammo < 10 ) {
		amount = 100;
	} else if ( variant == gameVariant_t::JK3SP ) {
		if ( ammo < primary ) {
			amount = primary > maximum / 10 ? maximum : primary * 10;
		} else if ( ammo < alternate ) {
			amount = alternate > maximum / 5 ? maximum : alternate * 5;
		} else {
			return ammo;
		}
	} else {
		return ammo;
	}
	return amount < maximum - ammo ? ammo + amount : maximum;
}

// PM_DoChargingAmmoUsage allows a final partial DEMP2 or disruptor charge.
// A pistol shortens the charge by whole units and must still pay for one.
constexpr int NPCShotCost( int ammo, int cost, bool partial ) {
	return partial && ammo > 0 && cost > ammo ? ammo : cost;
}
}
