// Copyright (C) 2026 JKX
#pragma once
#include "../../mp/Armor.h"

namespace jkx {
// Both Update loops compare with lastShieldInc but never advance it.
// After that initial gate each update restores one point until full.
// A depleted shield stays down, even with no pilot aboard.
constexpr bool RechargeShieldJK3( int now, int interval, int charge, int maximum ) {
	return interval > 0 && now >= interval && charge > 0 && charge < maximum;
}

constexpr int ShieldTenthsJK3( int charge, int maximum ) {
	return maximum > 0 ? 10 * charge / maximum : 0;
}

constexpr int VehicleDeathDelayJK3( int overrideMS, int profileMS ) {
	return overrideMS ? overrideMS : profileMS;
}
} // namespace jkx
