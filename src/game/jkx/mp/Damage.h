// Copyright (C) 2026 JKX
#pragma once

class idDict;
class idEntity;

namespace jkx {
struct damageImpulseMP_t {
	int	  amount;
	float scale;
	bool  lock;
};

// G_Damage takes momentum from the incoming hit before armor, team
// protection or self damage. A rocket jump still gets the full impulse.
constexpr damageImpulseMP_t DamageImpulseMP( bool academy, int damage, bool noKnockback, bool saber,
											 float saberDmgVelocityScale ) {
	if ( damage <= 0 || noKnockback ) {
		return { 0, 0.0f, false };
	}
	const int amount = damage > 200 ? 200 : damage;
	if ( academy && saber ) {
		// Raven checks the integer cvar for the movement timer even though
		// fractional values still impart velocity.
		return { amount, saberDmgVelocityScale, int( saberDmgVelocityScale ) != 0 };
	}
	return { amount, 1.0f, true };
}

bool SaberDamageMP( const char *name );
damageImpulseMP_t DamageImpulseMP( bool academy, int damage, const idDict &damageDef );

struct damageFlagsMP_t {
	bool halfAbsorb;
	bool halfReduction;
	bool demp;
};

damageFlagsMP_t DamageFlagsMP( const idDict &damageDef, const idEntity *inflictor );
int SiegeDamageMP( int damage, const idDict &damageDef, bool saber );

// G_Damage protects a fresh spawn from other players, never the world
// or the player's own splash. Friendly fire does not bypass this window.
constexpr bool PlayerDamageAllowedMP( int now, int invulnerableTimer, bool otherPlayer, bool friendly, bool godmode ) {
	return !godmode && ( !otherPlayer || ( !friendly && now >= invulnerableTimer ) );
}

constexpr int SiegeDamageMP( int damage, bool saber, bool explosive, bool blade ) {
	if ( damage <= 0 ) {
		return damage;
	}
	if ( saber && explosive ) {
		// Raven's actual multiplier is three quarters despite its half-damage comment.
		return damage == 1 ? 1 : damage * 3 / 4;
	}
	if ( !saber && blade && damage < 100 ) {
		return damage < 25 ? damage * 4 : 100;
	}
	return damage;
}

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
