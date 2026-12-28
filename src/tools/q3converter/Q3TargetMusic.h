// Copyright (C) 2026 JKX
#pragma once

#include "../../game/jkx/common/gamesys/MusicTokens.h"

namespace q3converter {
// Raven's MP3_IsValid requests stereo music. minimp3 returns 16-bit PCM.
constexpr bool ArenaScoreFormat( int frames, int layer, int channels, int rate ) {
	return frames > 0 && layer == 3 && channels == 2 && rate == 44100;
}

using jkx::ParseTargetMusic;
using jkx::targetMusicTracks_t;

struct targetMusicBinding_t {
	const char *key;
	bool		dynamicFlag;
	bool		profile;
};

// The world music owner starts the track after level setup. Never let
// idEntity::Spawn play it as an ordinary ambient sound via s_shader.
constexpr targetMusicBinding_t TargetMusicBinding( int entity, bool mp, bool dynamic, bool compound ) {
	if ( entity == 0 ) {
		return { "snd_level_music", dynamic && !mp, dynamic && !mp };
	}
	return { dynamic ? "music_dynamic" : "s_shader", false, dynamic && compound };
}
} // namespace q3converter
