// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {
// NAVNEW_PushBlocker only asks NPCs to step aside. Academy SP retained
// BG_AddPushVecToUcmd but switched navigation and has no active writer.
constexpr bool PushBlockerAllowed( gameVariant_t variant, bool npc, bool busy, int shoveCount ) {
	return ( variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3MP ) && npc && !busy && shoveCount <= 30;
}

constexpr float PushDistance( float width, float blockerWidth ) {
	return ( width + blockerWidth ) * 1.2f;
}

constexpr int PushSide( float left, float right ) {
	if ( left == 0.0f && right == 0.0f ) {
		return 0;
	}
	return left >= right ? -1 : 1;
}

// NAVNEW_DanceWithBlocker uses > -50 for the second branch, even for
// someone moving straight ahead. Both branches bypass the shove.
constexpr bool DanceWithBlocker( bool moving, float lateral ) {
	return moving && lateral > -50.0f;
}

constexpr float PushComponent( float command, float speed ) {
	return command / 127.0f * speed;
}

constexpr float ProjectedPushSpeed( gameVariant_t variant, float combined, float base ) {
	// SP writes normalized length to integral ps.speed. For on-foot MP NPCs
	// BG_AdjustClientSpeed restores basespeed before PM_WalkMove.
	return variant == gameVariant_t::JK3MP ? base : float( int( combined ) );
}

constexpr bool PushExpired( int deadline, int now ) {
	return deadline < now;
}
} // namespace jkx
