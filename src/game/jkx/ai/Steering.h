// Copyright (C) 2026 JKX
#pragma once

#include "../movement/PushCommand.h"

namespace jkx {

// NAV_CheckAhead accepts a perfectly clear trace even on a steep slope.
// Only the short-of-goal tolerance and door exception impose a step limit.
constexpr bool CheckAhead( float fraction, float height, float distance, float width, bool door, bool flying ) {
	if ( fraction >= 1.0f ) {
		return true;
	}
	if ( !flying && ( height > 48 || height < -48 ) ) {
		return false;
	}
	return distance <= width || fraction >= 1.0f - width / distance ||
		   ( door && fraction * distance >= 16.0f && height >= -48 && height <= 48 );
}

// Raven's second test is strictly GREATER than -50, so a moving blocker
// with no lateral component still causes a dodge to our right.
constexpr int DodgeSide( bool moving, float lateral ) {
	return !DanceWithBlocker( moving, lateral ) ? 0 : lateral > 50.0f ? -1 : 1;
}

constexpr float SidestepArc( float distance, float radius ) {
	return distance <= radius ? 135.0f : radius / distance * 90.0f;
}

constexpr int Sidestep( float right, float left, float distance, float radius, int held ) {
	if ( held ) {
		return ( held > 0 ? right : left ) >= 1.0f ? held : 0;
	}
	if ( right >= 1.0f ) {
		return 1;
	}
	if ( left >= 1.0f ) {
		return -1;
	}
	if ( right * distance >= radius || left * distance >= radius ) {
		return right >= left ? 1 : -1;
	}
	return 0;
}

constexpr int BlockedLimit( bool routed, bool alternate ) {
	return routed || alternate ? 5 : 30;
}

}
