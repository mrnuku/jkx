// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {
constexpr bool ActorShadow( gameVariant_t variant, int mode, bool cloaked, bool dead, bool tricked, bool sand ) {
	if ( variant == gameVariant_t::NONE || !mode || ( cloaked && variant != gameVariant_t::JK2MP ) ) {
		return false;
	}
	if ( variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP ) {
		return !dead && !tricked;
	}
	return variant != gameVariant_t::JK3SP || !sand;
}

constexpr bool ContactShadow( gameVariant_t variant, int mode, bool camera ) {
	return mode == 1 || ( variant == gameVariant_t::JK3SP && mode == 2 && camera );
}

constexpr float ShadowTexCoord( float offset, float radius ) {
	return 0.5f + offset / ( 2 * radius );
}

constexpr int ActorShadowRadius( gameVariant_t variant, bool riding, bool walker, bool rancor, bool drone ) {
	if ( variant == gameVariant_t::JK3MP ) {
		return riding ? 0 : drone ? 8 : 24;
	}
	if ( variant == gameVariant_t::JK2MP ) {
		return 24;
	}
	return walker || ( variant == gameVariant_t::JK3SP && rancor ) ? 64 : 16;
}

constexpr int WakeHeight( bool multiplayer, int eyeHeight ) {
	return multiplayer || eyeHeight + 5 > 32 ? 32 : eyeHeight + 5;
}

constexpr float WakeAlpha( int speedSquared ) {
	return 0.2f + 0.6f * ( speedSquared >= 8192 ? 1.0f : speedSquared / 8192.0f );
}

constexpr int WakeDelay( float sample ) {
	return 125 + int( sample * 50 );
}
} // namespace jkx
