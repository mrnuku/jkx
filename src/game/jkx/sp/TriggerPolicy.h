// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {

constexpr int VISIBLE_CHECK_MSEC = 200;

constexpr bool WithinTriggerDistance( float separation, int distance ) {
	return separation < distance;
}

constexpr bool VisibleTriggerRequiresSight( gameTitle_t title, int flags ) {
	return title == GAME_JK3 && ( flags & 2 );
}

constexpr bool InTriggerView( float separation, float radius, float dot, float fov ) {
	// SP_trigger_visible uses a linear threshold, not a cosine. The
	// fallback is 0.7 even though the editor describes it as 30 degrees.
	return separation < ( radius > 0 ? radius : 512.0f ) && dot > ( fov > 0 ? 1.0f - fov / 90.0f : 0.7f );
}

} // namespace jkx
