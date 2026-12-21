#pragma once

#include "../sp/ClassDamage.h"

namespace jk2 {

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
