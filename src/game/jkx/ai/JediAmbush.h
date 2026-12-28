// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Jedi_CheckAmbushPlayer skips the angle check directly below the
// ambusher. The vertical band and clear line of sight still apply.
constexpr bool JediAmbushRange( float height, float horizontalSquared, bool insideCone ) {
	return height > 0 && height <= 512 &&
		   ( horizontalSquared <= 4096 || ( horizontalSquared <= 147456 && insideCone ) );
}

} // namespace jkx
