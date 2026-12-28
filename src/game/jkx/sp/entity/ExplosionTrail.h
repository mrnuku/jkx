// Copyright (C) 2026 JKX
#pragma once

#include "../../GameVariant.h"

namespace jkx {
constexpr int TRAIL_LINK_DELAY	   = 500;
constexpr int TRAIL_PULSE_INTERVAL = 50;

constexpr bool ExplosionTrail( gameVariant_t variant, bool named ) {
	return named && ( variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP );
}

constexpr float TrailDrop( int flags, float gravity, float seconds ) {
	return flags & 1 ? 0.5f * gravity * seconds * seconds : 0.0f;
}

// SURF_NOIMPACT suppresses the blast, but the impact effect and end
// sound are outside that branch in both versions of fx_explosion_trail_think.
constexpr bool TrailBlast( bool noImpact, int damage, int radius ) {
	return !noImpact && damage != 0 && radius != 0;
}
}
