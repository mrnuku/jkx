// Copyright (C) 2026 JKX
#pragma once

#include "BotTactics.h"

namespace jkx {
// BotSelectIdealWeapon walks WP_* ordinals. Academy's weapon cycling
// order puts concussion before rockets, unlike the weapon data table.
constexpr int BotWeaponSlotMP( bool academy, int index ) {
	constexpr int outcast[]		= { 12, 2, 0, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11 };
	constexpr int jediAcademy[] = { 15, 12, 2, 0, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 14, 13 };
	return academy ? jediAcademy[ index ] : outcast[ index ];
}

constexpr bool BotWeaponSelectableMP( int slot, bool academy, int reserve, bool enemy, float distance ) {
	return ( slot != 9 || ( enemy && distance < 700 ) ) &&
		   reserve >= ShotCost( ArenaWeapon( slot, academy ), false, academy );
}

constexpr float BotCombatHalfAngleMP( int slot, float distance, bool charging ) {
	const float fov = charging ? 160.0f : slot == 8 || slot == 9 ? 40.0f : 60.0f;
	return distance < 128 ? fov : fov * 0.5f;
}

constexpr botFire_t BotThermalFireMP( float distance, int held, bool alternate ) {
	if ( held < 0 ) {
		return distance > 512 && distance < 800 ? botFire_t::secondary : botFire_t::primary;
	}
	if ( held >= distance * 2 || held >= 4000 || distance <= 64 ) {
		return botFire_t::release;
	}
	return alternate ? botFire_t::secondary : botFire_t::primary;
}

constexpr botFire_t BotPrimaryChargeMP( botFire_t choice, int slot, int held, int chargeTime ) {
	return choice == botFire_t::primary && ( slot == 3 || slot == 4 ) && held >= chargeTime ? botFire_t::release
																							: choice;
}
}
