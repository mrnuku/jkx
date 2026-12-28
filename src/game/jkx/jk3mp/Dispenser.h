// Copyright (C) 2026 JKX
#pragma once
#include "../mp/Charge.h"
#include "../mp/ItemTouch.h"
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
	if ( slot < 0 || slot == 2 || slot == 12 || slot > 14 ) {
		return { };
	}
	const weapon_t weapon = ArenaWeapon( slot, true );
	const int interval	  = slot == 4 ? ChargeRule( weapon, true ).fireTime : FireRule( weapon, false, true ).fireTime;
	return { ArenaAmmoSlot( slot ), ArenaAmmoLimit( slot, 300 ), ShotCost( weapon, false, true ), interval };
}

constexpr int SupplyAmountJK3MP( int current, int maximum, int amount ) {
	return current < 0 || current >= maximum ? 0 : ( maximum - current < amount ? maximum - current : amount );
}

struct dispenserTransfer_t {
	int	 heal;
	int	 refill;
	int	 nextSupply;
	bool supplying;
};

constexpr dispenserTransfer_t DispenserTransferJK3MP( int health, int maxHealth, const dispenserAmmo_t &ammo,
													  int reserve, int now, int debounce ) {
	dispenserTransfer_t transfer = { 0, 0, debounce, false };
	if ( health <= 0 ) {
		return transfer;
	}
	transfer.heal = SupplyAmountJK3MP( health, maxHealth, 4 );
	// G_CanUseDispOn tests the pool deficit, not the size of the grant.
	// A zero-cost shot still starts the supplier's normal fire interval.
	transfer.supplying = reserve >= 0 && reserve < ammo.maximum;
	if ( transfer.supplying && debounce < now ) {
		transfer.refill		= SupplyAmountJK3MP( reserve, ammo.maximum, ammo.cost );
		transfer.nextSupply = now + ammo.interval;
	}
	return transfer;
}

constexpr int TOSS_DEBOUNCE_TIME	  = 5000;
constexpr int TOSSED_ITEM_STAY_PERIOD = 20000;

constexpr bool TossReadyJK3MP( int now, int debounce, bool busy, bool hand, bool ammoDispenser ) {
	return ammoDispenser && !busy && !hand && now >= debounce;
}

constexpr bool TouchSupplyJK3MP( bool owner, int age, float x, float y, float z ) {
	return ( !owner || age >= 1000 ) && PlayerTouchesItemMP( x, y, z, false );
}

// Touch_Item lets a wounded walker consume ammo_all despite the ordinary NPC pickup exclusion.
constexpr int WalkerSupplyGainJK3MP( int health, int maximum ) {
	return health > 0 && health < maximum ? ( maximum - health < 80 ? maximum - health : 80 ) : 0;
}

constexpr int AmmoAllGainJK3MP( int slot, bool siege, bool doubled, bool owned, int reserve ) {
	// Pickup_Ammo always grants the four basic pools. Only Siege also
	// supplies explosives, and only for weapons the player already has.
	const int amount = slot >= 9 ? ( siege && owned ? 2 : 0 ) : slot == 8 ? ( siege ? 5 : 2 ) : ( siege ? 100 : 50 );
	return reserve < 0 ? 0
					   : ArenaAmmoAfterPickup( true, reserve, ArenaAmmoLimit( slot, 300 ), amount, doubled ) - reserve;
}

constexpr int DispenserLoopJK3MP( int now, int healedUntil, int suppliedUntil ) {
	return now < healedUntil ? 1 : now < suppliedUntil ? 2 : 0;
}

constexpr bool RepairableJK3MP( bool siege, int classIndex, int health, int maximum ) {
	return siege && classIndex >= 0 && health > 0 && health < maximum;
}

constexpr bool UseToBoardJK3MP( bool scoped, bool binoculars ) {
	return !scoped && !binoculars;
}

constexpr int RepairPointsJK3MP( int now, int deadline, int health, int maximum ) {
	return deadline < now ? SupplyAmountJK3MP( health, maximum, 10 ) : 0;
}
}
