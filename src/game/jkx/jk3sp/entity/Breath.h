// Copyright (C) 2026 JKX
#pragma once

class idDict;

namespace jkx {
void InitBreath( const idDict &args );

enum class breathPuff_t {
	NONE,
	COLD,
	BUBBLES
};

constexpr bool BreathDue( int mode, bool thirdPerson, bool dead, int now, int deadline ) {
	return mode != 0 && thirdPerson && !dead && deadline <= now;
}

constexpr breathPuff_t BreathPuff( int mode, bool water ) {
	// CG_BreathPuffs tests bubbles first. Forced cold breath (2) also
	// reaches the second branch underwater.
	if ( water && ( mode == 1 || mode == 3 ) ) {
		return breathPuff_t::BUBBLES;
	}
	return mode == 1 || mode == 2 ? breathPuff_t::COLD : breathPuff_t::NONE;
}

constexpr int BreathDelay( bool speaking ) {
	return speaking ? 300 : 3000;
}

// CG facial updates pull a long idle breath forward on the first
// voiced syllable, without resetting the shorter speech interval.
constexpr bool AdvanceBreath( int level, int now, int deadline ) {
	return level > 0 && deadline > now + BreathDelay( true );
}
} // namespace jkx
