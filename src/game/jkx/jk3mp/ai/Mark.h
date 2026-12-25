#pragma once

#include "../../ai/MarkPolicy.h"

namespace jkx {
// Mark I has a left and right weapon followed by six tubes. Mark II
// indexes only its three canisters. The replicated mask is cumulative.
constexpr int MarkMaskJK3MP( bool second, int mask ) {
	return mask & ( second ? 7 : 255 );
}

constexpr bool MarkBrokenJK3MP( bool second, int mask ) {
	return second ? MarkMaskJK3MP( true, mask ) != 0 : ( mask & 3 ) == 3;
}

constexpr bool MarkCorpseShotJK3MP( bool rocket, int mask, int roll ) {
	return !( mask & ( rocket ? 2 : 1 ) ) && roll == 1;
}

constexpr bool MarkAdvanceJK3MP( int distanceSq, bool ready ) {
	return !ready && distanceSq > 128 * 128;
}
}
