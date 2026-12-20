#pragma once
#include "../mp/Charge.h"
#include "../mp/Pickup.h"

class idEntity;
class idPlayer;

namespace jkx {
bool TryHealJK3MP( idPlayer &actor, idEntity &target, int maxHealth, idEntity *linked = nullptr );

constexpr bool HasDispenserJK3MP( int holdables ) {
	// TryUse tests either bit once, then services both needs independently.
	return ( holdables & ( ( 1 << 8 ) | ( 1 << 9 ) ) ) != 0;
}

struct dispenserAmmo_t {
	int slot;
	int maximum;
	int cost;
	int interval;
};

constexpr dispenserAmmo_t DispenserAmmoJK3MP( int slot ) {
	// G_CanUseDispOn reads the stock ammoData maximum, even for an
	// extra-ammo Siege class. A pistol uses blaster cells but costs zero.
	if ( slot < 0 || slot == 2 || slot > 11 ) {
		return { };
	}
	constexpr weapon_t weapons[] = { weapon_t::WP_BRYAR_PISTOL, weapon_t::WP_BLASTER,	weapon_t::WP_SABER,
									 weapon_t::WP_DISRUPTOR,	weapon_t::WP_BOWCASTER, weapon_t::WP_REPEATER,
									 weapon_t::WP_DEMP2,		weapon_t::WP_FLECHETTE, weapon_t::WP_ROCKET_LAUNCHER,
									 weapon_t::WP_THERMAL,		weapon_t::WP_TRIP_MINE, weapon_t::WP_DET_PACK };
	const weapon_t	   weapon	 = weapons[ slot ];
	const int		   interval	 = slot >= 9   ? 800
								   : slot == 4 ? ChargeRule( weapon, true ).fireTime
											   : FireRule( weapon, false, true ).fireTime;
	return { slot ? slot : 1, ArenaAmmoLimit( slot, 300 ), ShotCost( weapon, false, true ), interval };
}

constexpr int SupplyAmountJK3MP( int current, int maximum, int amount ) {
	return current < 0 || current >= maximum ? 0 : ( maximum - current < amount ? maximum - current : amount );
}

constexpr int TOSS_DEBOUNCE_TIME	  = 5000;
constexpr int TOSSED_ITEM_STAY_PERIOD = 20000;

constexpr bool TossReadyJK3MP( int now, int debounce, bool busy, bool hand, bool ammoDispenser ) {
	return ammoDispenser && !busy && !hand && now >= debounce;
}

constexpr bool TouchSupplyJK3MP( bool owner, int age, float x, float y, float z ) {
	// G_TouchTriggers searches 40 units plus the 8-unit pack and 1-unit
	// link padding. This clips the -50 edge of BG_PlayerTouchesItem.
	return ( !owner || age >= 1000 ) && x >= -49 && x <= 44 && y >= -36 && y <= 36 && z >= -36 && z <= 36;
}

constexpr int AmmoAllGainJK3MP( int slot, bool siege, bool doubled, bool owned, int reserve ) {
	// Pickup_Ammo always grants the four basic pools. Only Siege also
	// supplies explosives, and only for weapons the player already has.
	const int amount = slot >= 9 ? ( siege && owned ? 2 : 0 ) : slot == 8 ? ( siege ? 5 : 2 ) : ( siege ? 100 : 50 );
	return SupplyAmountJK3MP( reserve, ArenaAmmoLimit( slot, 300 ) * ( doubled ? 2 : 1 ), amount );
}

constexpr int DispenserLoopJK3MP( int now, int healedUntil, int suppliedUntil ) {
	return now < healedUntil ? 1 : now < suppliedUntil ? 2 : 0;
}

constexpr bool RepairableJK3MP( bool siege, int classIndex, int health, int maximum ) {
	return siege && classIndex >= 0 && health > 0 && health < maximum;
}
}
