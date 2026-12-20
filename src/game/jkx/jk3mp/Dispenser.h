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

constexpr int DispenserLoopJK3MP( int now, int healedUntil, int suppliedUntil ) {
	return now < healedUntil ? 1 : now < suppliedUntil ? 2 : 0;
}

constexpr bool RepairableJK3MP( bool siege, int classIndex, int health, int maximum ) {
	return siege && classIndex >= 0 && health > 0 && health < maximum;
}
}
