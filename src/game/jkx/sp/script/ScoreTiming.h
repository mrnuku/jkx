// Copyright (C) 2026 JKX
#pragma once

#include "ScorePolicy.h"

namespace jkx {
constexpr int SCORE_CROSSFADE_MS = 1000;

// S_UpdateBackgroundTrack starts the next cue while there is still room
// for two fade intervals. The boundary itself stays on the current track.
constexpr bool ScoreTail( int remaining ) {
	return remaining < 2 * SCORE_CROSSFADE_MS;
}

constexpr bool ScoreStartsFull( scoreState_t current, scoreState_t next ) {
	return next == SCORE_DEATH || ( next == SCORE_ACTION && current != SCORE_SILENCE && current != SCORE_ACTION );
}

// Raven's sorted equal_range starts at the strict predecessor, then the
// matching or next time. Keep that priority even for unsorted profile keys.
// The tolerance covers slow frames but never wraps around a loop seam.
constexpr bool PreferScoreExit( int elapsed, int candidate, int selected ) {
	if ( candidate < 0 || candidate < elapsed - 300 || candidate > elapsed + 300 ) {
		return false;
	}
	if ( selected < 0 ) {
		return true;
	}
	if ( candidate < elapsed ) {
		return selected >= elapsed || candidate > selected;
	}
	return selected >= elapsed && candidate < selected;
}

constexpr int ScoreEntryIndex( int count, int draw, int previous ) {
	return count > 1 && draw == previous ? ( draw + 1 ) % count : draw;
}
} // namespace jkx
