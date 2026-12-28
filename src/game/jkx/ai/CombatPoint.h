// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {

// A live reservation has two matching spawn IDs. Slot reuse, death, and
// interrupted handoffs must not leave the marker unavailable to the squad.
constexpr bool AvailableCombatPoint( int actor, int point, int owner, int claimed, bool alive, bool hidden ) {
	return owner == 0 || owner == actor || claimed != point || !alive || hidden;
}

constexpr bool OwnsCombatPoint( int actor, int point, int owner, int claimed ) {
	return point != 0 && actor != 0 && actor == owner && point == claimed;
}

} // namespace jkx
