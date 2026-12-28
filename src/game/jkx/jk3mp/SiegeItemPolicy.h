// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr bool SiegePickup( int health, bool spectator, bool busy, int side, int prohibited, bool gameOn ) {
	return gameOn && health > 0 && !spectator && !busy && ( side == 1 || side == 2 ) && side != prohibited;
}

constexpr bool SiegeDelivery( bool owner, int side, int prohibited, bool matchingGoal ) {
	return owner && matchingGoal && side != prohibited;
}

constexpr bool SiegePickupTarget( bool once, bool pickedUp ) {
	return !once || !pickedUp;
}

constexpr int SiegeItemCharge( int health, int maximum, int amount, int deadline, int now ) {
	return health > 0 && health < maximum && deadline < now && amount > 0
			   ? health + ( amount > maximum - health ? maximum - health : amount )
			   : health;
}

constexpr int siegeReturnDelayMP = 20000;

constexpr bool SiegeReturnDue( int deadline, int now ) {
	return deadline && deadline < now;
}
}
