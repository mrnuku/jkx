// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// NPC_LadderMove only takes vertical control. Facing and the step off
// the top are still decisions for the normal movement controller.
constexpr int LadderCommand( float dz, bool grounded, bool arena, bool water ) {
	if ( arena && !water ) {
		// Academy MP only records point contents when MASK_WATER overlaps.
		return 0;
	}
	return dz > 0 ? 127 : dz < 0 && !grounded ? -127 : 0;
}
}
