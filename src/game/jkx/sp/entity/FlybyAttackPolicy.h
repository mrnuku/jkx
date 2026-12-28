// Copyright (C) 2026 JKX
#pragma once

#include "../../GameVariant.h"

namespace jkx {
constexpr bool FlybyAttackEnabled( gameVariant_t variant, bool paired ) {
	// Academy retains TieFighterThink in the source but only assigns
	// TieFighterUse. The two offset shots have no individual launch sound.
	return paired ? variant == gameVariant_t::JK3SP : variant == gameVariant_t::JK2SP;
}

constexpr bool FlybyFireSound( bool paired, int soundIndex ) {
	return !paired && soundIndex >= 1 && soundIndex <= 3;
}

} // namespace jkx
