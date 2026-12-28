// Copyright (C) 2026 JKX
#pragma once

#include "../../GameVariant.h"

namespace jkx {

enum class flyby_t {
	INACTIVE,
	FIGHTER,
	PAIRED,
	BOMBER
};

constexpr flyby_t FlybyMode( gameTitle_t title, bool bomber, bool splash ) {
	if ( title == GAME_JK2 && !bomber ) {
		return flyby_t::FIGHTER;
	}
	if ( title == GAME_JK3 ) {
		// Academy disables autonomous fire for the map-object fighter.
		// A destructive flyby instead fires both guns on each use.
		if ( bomber ) {
			return flyby_t::BOMBER;
		}
		if ( splash ) {
			return flyby_t::PAIRED;
		}
	}
	return flyby_t::INACTIVE;
}

constexpr bool FlybyEngineLoop( flyby_t mode, bool hidden, bool broken ) {
	return !hidden && !broken && ( mode == flyby_t::PAIRED || mode == flyby_t::BOMBER );
}

constexpr float FighterBank( float speed, float side ) {
	return -( speed > 10.0f ? 10.0f : speed ) * side;
}

constexpr bool FighterAttack( float distance, float approach, float facing, int deadline, int now ) {
	return approach > 0.0f && distance < 1024.0f && facing > 0.7f && deadline < now;
}

constexpr int FighterPass( float distance, float approach, int debounce, int now ) {
	if ( distance < 1024.0f ) {
		if ( approach > 0.0f ) {
			// Raven writes a literal 2000, then -1 as the pass continues.
			// The sound can only rearm once the fighter leaves range.
			return debounce ? -1 : 2000;
		}
	} else if ( debounce < now ) {
		return 0;
	}
	return debounce;
}

constexpr bool BomberAttack( int playerHealth, float distance, int deadline, int now ) {
	return playerHealth > 0 && distance < 1600.0f && deadline < now;
}

} // namespace jkx
