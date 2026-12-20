#pragma once

#include "../GameVariant.h"

namespace jkx {

constexpr bool TrainStarts( gameVariant_t variant, bool named, int flags ) {
	return variant == gameVariant_t::JK2MP || !named || ( flags & 1 );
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

} // namespace jkx
