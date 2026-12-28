// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {
constexpr int WELDER_INTERVAL = 200;

constexpr bool WelderAvailable( gameVariant_t variant ) {
	return variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP;
}

// SP_misc_model_welder waits a second on spawn. welder_use starts an
// already placed arm after just one server frame.
constexpr int WelderDelay( int flags, bool spawning ) {
	return ( flags & 1 ) ? -1 : ( spawning ? 1000 : 100 );
}
}
