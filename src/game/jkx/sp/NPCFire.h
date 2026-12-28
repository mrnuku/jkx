// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {
// CG_Player consumes a single flash, retaining the primary effect if the
// alternate has no override. An empty effect has no separate sound cue.
constexpr const char *AnimationFlashJK3SP( bool alternate, const char *primary, const char *secondary ) {
	return alternate && secondary[ 0 ] ? secondary : primary;
}

// Q3_SetAim uses atoi and ignores values outside the 1..5 scale.
constexpr int ScriptAimSP( float value ) {
	return value >= 1.0f && value < 6.0f ? int( value ) : 0;
}

// SCF_DONT_FIRE stops autonomous choices. Explicit SCF_FIRE_WEAPON
// still requests WeaponThink, including the windup of a charged shot.
constexpr bool SuppressChargeSP( bool suppressed, bool forced ) {
	return suppressed && !forced;
}

// NPC_ExecuteBState protects surrendering and escorted prisoners.
// Academy's rampaging creatures ignore that rule except for Tuskens.
constexpr bool SparePrisonerSP( bool academy, bool hostile, bool freeTeam, bool tusken, int draw ) {
	return !hostile && ( !academy || !freeTeam || ( tusken && draw != 0 ) );
}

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
