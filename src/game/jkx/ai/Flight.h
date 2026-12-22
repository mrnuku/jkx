#pragma once

namespace jkx {
// Raven's SP ground trace ignores custom gravity-free actors. The arena
// navigator also treats a zero-gravity world as flight. Native FlyMove
// retains a gravity vector for orientation even when it suspends gravity.
constexpr bool FlyingCreature( bool arena, bool flyMove, bool noGravity, float gravityZ, float worldGravity ) {
	return flyMove || noGravity || ( gravityZ >= 0.0f && ( arena || worldGravity > 0.0f ) );
}

constexpr float NavigationHeightJK3MP( bool flying, float delta ) {
	return !flying && delta >= -24.0f && delta <= 24.0f ? 0.0f : delta;
}
}
