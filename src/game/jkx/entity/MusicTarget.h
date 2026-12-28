// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {
constexpr bool ArenaLevelMusic( gameVariant_t variant, bool selected ) {
	// CG_StartMusic consumes CS_MUSIC on both titles. Only Academy can
	// subsequently change the configstring via target_play_music.
	return !selected && ( variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP );
}

constexpr bool MusicTarget( gameVariant_t variant ) {
	return variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP || variant == gameVariant_t::JK3MP;
}

// SV_SetConfigstring does not broadcast a repeated value. The target's
// use behavior still executes on each activation before this comparison.
constexpr bool ChangeTargetMusic( gameVariant_t variant, bool sameMusic ) {
	return MusicTarget( variant ) && !sameMusic;
}
} // namespace jkx
