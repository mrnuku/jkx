// Copyright (C) 2026 JKX
#pragma once

#include "../sp/ClassDamage.h"

namespace jk2 {

// RB_SurfaceLathe sweeps the cubic profile in steps of .05 over one second.
constexpr int GalakBands( int age ) {
	return age < 0 ? 0 : age >= 1000 ? 20 : age * 101 / 5000;
}

constexpr float GalakRadius( float t ) {
	const float s = 1 - t;
	return 0.5f * s * s * s + 150 * t * s * s + 405 * t * t * s;
}

constexpr float GalakHeight( float t ) {
	const float s = 1 - t;
	return 255 * t * s * s - 300 * t * t * s - 90 * t * t * t;
}

constexpr float GalakRipple( int age ) {
	return age < 0 || age >= 1000 ? 0.0f : 0.08f * ( 1 - age * 0.001f );
}


// Outcast AI_GalakMech.cpp and g_combat.cpp (CheckArmor and G_Damage).
struct galakShield_t {
	static constexpr int capacity		 = 500;
	static constexpr int generatorHealth = 25;
	int					 armor			 = 0;
	int					 rechargeCount	 = 0;
	int					 rechargeTime	 = 0;

	// Pickup_Armor replenishes STAT_ARMOR up to max health. Only the
	// timed recharge in NPC_BSGM_Default checks room for the larger hull.
	bool PickupArmor( int maxHealth, int quantity ) {
		const int added = jkx::ArmorPickupAmount( armor, maxHealth, quantity );
		armor += added;
		return added > 0;
	}

	int SaberDamage( int damage ) {
		if ( damage <= 0 ) {
			return 0;
		}
		if ( armor > 0 ) {
			armor = damage < armor ? armor - damage : 0;
			return 0;
		}
		return damage / 4 + ( damage % 4 != 0 );
	}

	bool NeedsClearance( int now, int generatorDamage ) {
		if ( armor > 0 ) {
			return false;
		}
		if ( rechargeTime == 0 && generatorDamage < generatorHealth ) {
			if ( rechargeCount < 12 ) {
				++rechargeCount;
			}
			rechargeTime = now + rechargeCount * 5000;
		}
		return rechargeTime != 0 && now > rechargeTime;
	}

	// NPC_GM_Pain cancels even a pending recharge when the exposed antenna breaks.
	bool BreakGenerator( int locationDamage ) {
		if ( armor > 0 || locationDamage <= generatorHealth ) {
			return false;
		}
		rechargeTime = 0;
		return true;
	}

	void Raise( ) {
		armor		 = capacity;
		rechargeTime = 0;
	}
};

} // namespace jk2
