// Copyright (C) 2026 JKX
#pragma once

// Ordinals are saved. Append new states without renumbering existing ones.
enum scoreState_t {
	SCORE_START,
	SCORE_EXPLORE,
	SCORE_ACTION,
	SCORE_TRANSITION,
	SCORE_SILENCE,
	SCORE_OVERRIDE,
	SCORE_DEATH,
	SCORE_DEAD_SILENCE,
	SCORE_BOSS
};

namespace jkx {
// A literal file has priority over the dynamic lookup. A dynamic label
// may still have an exported explore loop if its score isn't available.
constexpr bool TryScoreProfile( bool hasLiteral, bool dynamicLabel ) {
	return !hasLiteral || dynamicLabel;
}

enum class targetFade_t {
	KEEP,
	MUTE,
	RESUME
};

// Raven's non-dynamic track keeps advancing during silence. Only adjust
// its gain when the requested state changes or a new track starts.
constexpr targetFade_t TargetMusicFade( bool started, bool muted, bool silence ) {
	if ( started ) {
		muted = false;
	}
	if ( silence == muted ) {
		return targetFade_t::KEEP;
	}
	return silence ? targetFade_t::MUTE : targetFade_t::RESUME;
}


// Raven's S_UpdateBackgroundTrack leaves the current track alone if the
// optional boss track is absent. A newly loaded score starts on explore.
constexpr scoreState_t BossMusicState( scoreState_t current, bool available ) {
	if ( current == SCORE_DEATH || current == SCORE_DEAD_SILENCE ) {
		return current;
	}
	if ( available ) {
		return SCORE_BOSS;
	}
	return current == SCORE_START || current == SCORE_OVERRIDE ? SCORE_EXPLORE : current;
}

// Music_StateCanBeInterrupted lets death take priority over the boss,
// with silence the only other dynamic request allowed to end the fight.
constexpr bool BossMusicCanYield( bool death, bool silence ) {
	return death || silence;
}
} // namespace jkx
