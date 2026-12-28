// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Pickup_Health uses the current signed count, even for a scripted
// reduction. Only zero falls back to the definition. The cap comes from
// the item type, so a count of 100 cannot turn a medpac into mega health.
constexpr int HealthPickupAmount( int health, int maximum, int quantity, int count ) {
	if ( health >= maximum ) {
		return 0;
	}
	const int amount = count ? count : quantity;
	return amount > maximum - health ? maximum - health : amount;
}
}
