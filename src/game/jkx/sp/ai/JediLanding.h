// Copyright (C) 2026 JKX
#pragma once

#include "../../weapon/JK2CombatPolicy.h"

namespace jkx {

// ClientThink_real rolls the jumper's rank before the support pain event.
// A failed roll still permits the ordinary supporting actor's rank test.
template<class Random> constexpr bool JediForceLandingJK3( Random &random, bool hostile, int rank ) {
	return hostile && random( jk2::RANK_CAPTAIN + 5 ) < rank;
}

} // namespace jkx
