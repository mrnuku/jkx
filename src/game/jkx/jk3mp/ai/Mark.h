// Copyright (C) 2026 JKX
#pragma once

#include "../../ai/MarkPolicy.h"

namespace jkx {
// Mark I has a left and right weapon followed by six tubes. Mark II
// indexes only its three canisters. The replicated mask is cumulative.
constexpr int MarkMaskJK3MP( bool second, int mask ) {
	return mask & ( second ? 7 : 255 );
}

constexpr bool MarkBrokenJK3MP( bool second, int mask, int count ) {
	return MarkTerminalHit( second, count, mask & 1, mask & 2 );
}

constexpr bool MarkCorpseShotJK3MP( bool rocket, int mask, int roll ) {
	return !( mask & ( rocket ? 2 : 1 ) ) && roll == 1;
}

}
