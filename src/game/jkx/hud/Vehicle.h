#pragma once

namespace jkx {
// The signed menu height grows up from the base. Both Academy modes
// truncate the scaled height before drawing the recharge strip.
constexpr int TurboHeightJK3( int elapsed, int recharge ) {
	return elapsed > recharge ? -14 : elapsed <= 0 || recharge <= 0 ? 0 : int( -14 * ( float( elapsed ) / recharge ) );
}
} // namespace jkx
