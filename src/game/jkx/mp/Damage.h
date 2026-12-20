#pragma once

class idDict;
class idEntity;

namespace jkx {
struct damageFlagsMP_t {
	bool halfAbsorb;
	bool halfReduction;
	bool demp;
};

damageFlagsMP_t DamageFlagsMP( const idDict &damageDef, const idEntity *inflictor );

// G_Damage changes self damage before CheckArmor, leaving the full
// impulse available for rocket jumps. Preserve an already rejected hit.
constexpr int SelfDamageMP( int damage, bool self, bool siege ) {
	if ( damage <= 0 || !self ) {
		return damage;
	}
	if ( siege ) {
		return damage + damage / 2;
	}
	return damage > 1 ? damage / 2 : 1;
}

// DEMP2 spends shields at full strength. Only the damage reaching the
// player gets the electrical discount, including the one-point minimum.
constexpr int HealthDamageMP( int damage, bool demp ) {
	if ( !demp || damage <= 0 ) {
		return damage;
	}
	return damage > 2 ? damage / 3 : 1;
}
} // namespace jkx
