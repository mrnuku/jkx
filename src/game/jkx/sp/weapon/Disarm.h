// Copyright (C) 2026 JKX
#pragma once

#include "../../weapon/WeaponIdentity.h"

namespace jkx {

// WP_NONE carries no inventory bit in the native slot table. A thermal
// disarm consumes one shot instead of relinquishing the weapon itself.
constexpr int DisarmedWeaponsSP( int owned, int slot, weapon_t equipped ) {
	return slot < 0 || slot >= 16 || equipped == weapon_t::WP_NONE || equipped == weapon_t::WP_THERMAL
			   ? owned
			   : owned & ~( 1 << slot );
}

}
