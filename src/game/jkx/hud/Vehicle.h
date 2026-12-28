// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// The signed menu height grows up from the base. Both Academy modes
// truncate the scaled height before drawing the recharge strip.
constexpr int TurboHeightJK3( int elapsed, int recharge, int height = -14 ) {
	return elapsed > recharge			   ? height
		   : elapsed <= 0 || recharge <= 0 ? 0
										   : int( height * ( float( elapsed ) / recharge ) );
}
} // namespace jkx
