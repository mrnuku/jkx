// Copyright (C) 2026 JKX
#pragma once
#include "../mp/Charge.h"

namespace jkx {
// OpenJK 260c59c2 BG_FixWeaponAttackAnim. The original table shifted
// the last two player weapons. PM_Weapon returns before this lookup for
// emplaced guns, and turrets have no selectable player slot.
constexpr const char *WeaponAttackClipJK3MP( int slot, bool fixed, const char *fallback ) {
	switch ( ArenaWeapon( slot, true ) ) {
		case weapon_t::WP_CONCUSSION:
			return fixed ? "BOTH_ATTACK3" : "BOTH_ATTACK2";
		case weapon_t::WP_BRYAR_PISTOL:
			return fixed ? "BOTH_ATTACK2" : "BOTH_STAND1";
		default:
			return fallback;
	}
}
} // namespace jkx
