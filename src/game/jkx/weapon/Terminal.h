// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {
// A non-predicting client accepts the server's effect message. Its terminal
// snapshot must still finish the projectile without playing the blast twice.
constexpr bool PlayDetonationGraph( bool detonateOnly, bool remoteClient, bool predicted ) {
	return !detonateOnly || !remoteClient || predicted;
}

// The shell's client lifetime is independent of the server's damage pulses.
constexpr int DempShellDuration( gameVariant_t variant ) {
	switch ( variant ) {
		case gameVariant_t::JK2SP:
		case gameVariant_t::JK3SP:
			return 1300;
		case gameVariant_t::JK2MP:
		case gameVariant_t::JK3MP:
			return 800;
		default:
			return 0;
	}
}

constexpr int DempShellScale( int charge ) {
	return 2 * ( charge < 1 ? 1 : charge > 3 ? 3 : charge );
}

enum class disruptorLine_t {
	MAIN_SP,
	MAIN_MP,
	ALT_SHOT,
	FULL_CHARGE
};

constexpr bool PelletSoundInRange( float distanceSquared ) {
	return distanceSquared <= 600.0f * 600.0f;
}

constexpr bool PelletMarkMP( bool multiplayer, float distanceSquared ) {
	return multiplayer && distanceSquared <= 900.0f * 900.0f;
}

constexpr disruptorLine_t DisruptorPath( gameVariant_t variant, bool alternate, bool fullCharge ) {
	if ( alternate ) {
		return fullCharge ? disruptorLine_t::FULL_CHARGE : disruptorLine_t::ALT_SHOT;
	}
	return variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP ? disruptorLine_t::MAIN_MP
																			  : disruptorLine_t::MAIN_SP;
}
}
