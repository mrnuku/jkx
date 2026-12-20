#pragma once

#include "../GameVariant.h"

namespace jkx {
constexpr bool MusicTarget( gameVariant_t variant ) {
	return variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP || variant == gameVariant_t::JK3MP;
}

// SV_SetConfigstring does not broadcast a repeated value. The target's
// use behavior still executes on each activation before this comparison.
constexpr bool ChangeTargetMusic( gameVariant_t variant, bool sameMusic ) {
	return MusicTarget( variant ) && !sameMusic;
}
} // namespace jkx
