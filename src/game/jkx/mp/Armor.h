// Copyright (C) 2026 JKX
#pragma once
#include "../weapon/JK2CombatPolicy.h"

namespace jkx {
// Both MP CheckArmor implementations protect the entire hit unless the attack
// requests half absorption. The bypass flag is handled by CalcDamagePoints.
constexpr shieldDamage_t CheckArmorMP( int damage, int armor, bool halfAbsorb, bool halfReduction ) {
	if ( damage <= 0 || armor <= 0 ) {
		return { damage, 0 };
	}
	const int eligible = halfAbsorb ? damage / 2 + damage % 2 : damage;
	const int save	   = eligible < armor ? eligible : armor;
	return { damage - save, halfReduction ? save / 2 : save };
}
} // namespace jkx
