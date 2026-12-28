// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"
#include "BinaryPolicy.h"

namespace jkx {

constexpr bool TrainFighter( gameVariant_t variant, int flags ) {
	return ( variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP ) && ( flags & 2048 );
}

constexpr bool TrainStarts( gameVariant_t variant, bool named, int flags ) {
	return variant == gameVariant_t::JK2MP || !named || ( flags & 1 );
}

// Reached_Train leaves a hidden train hidden during an ordinary wait.
// Only the detention fighter's Think_BeginMoving explicitly reveals it.
constexpr bool TrainHiddenSP( int cornerFlags, bool delayed, bool wasHidden ) {
	return ( cornerFlags & 2 ) || ( delayed && wasHidden );
}

constexpr bool TrainPathValid( gameVariant_t variant, int corners, bool closed ) {
	return corners >= 2 && ( closed || variant != gameVariant_t::JK2MP );
}

constexpr bool TrainLinear( gameVariant_t variant, bool linear, bool delayed ) {
	// Academy MP SetMoverState honors "linear", but Think_BeginMoving always restarts linearly.
	return linear || variant == gameVariant_t::JK2MP || ( delayed && variant == gameVariant_t::JK3MP );
}

constexpr int TrainDuration( float distance, float speed, float cornerSpeed ) {
	const float selected = cornerSpeed != 0 ? cornerSpeed : ( speed != 0 ? speed : 100 );
	const float duration = distance * 1000 / ( selected < 1 ? 1 : selected );
	// A zero-duration native extrapolation has no end event. Keep successive coincident corners distinct.
	return duration >= 1 ? int( duration ) : 1;
}

constexpr int TrainDamage( int flags, int damage ) {
	return flags & 4 ? 0 : ( damage != 0 ? damage : 2 );
}

constexpr int TrainCrush( gameVariant_t variant, int flags, int damage, bool client, bool dead, bool body ) {
	if ( variant != gameVariant_t::JK2MP && variant != gameVariant_t::JK3MP ) {
		return 0;
	}
	// G_MoverPush only crushes after a failed push. Academy checks for
	// corpses after the ordinary client branch, including on BLOCK_STOPS.
	if ( damage && client && ( flags & 32 ) ) {
		return damage;
	}
	return variant == gameVariant_t::JK3MP && ( body || ( client && dead ) ) ? 999 : 0;
}

constexpr bool UnlockTrain( gameVariant_t variant, int flags ) {
	return variant == gameVariant_t::JK3MP && ( flags & 16 );
}

constexpr int TrainReverseTime( int now, int duration, int start, int end, bool nonlinear, float degrees ) {
	// Physical blocking can postpone the native deadline. At a waiting
	// corner there is no active interpolation, so use SetMoverState's time.
	if ( !nonlinear ) {
		return BinaryReverseTime( now, duration, now - ( end ? end - duration : start ) );
	}
	const int total	  = duration - 50;
	const int partial = total - int( ( 90.0f - degrees ) / 90.0f * duration );
	return BinaryReverseTime( now, total, partial );
}

} // namespace jkx
