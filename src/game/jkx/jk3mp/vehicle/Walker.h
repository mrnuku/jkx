#pragma once

namespace jkx {
// WalkerNPC::WalkerYawAdjust uses the previous speed, even when starting
// or reversing. Scale the signed arc before applying Raven's turn limit.
constexpr float WalkerYawStepJK3MP( float arc, float speed, float maximum, float turning, float timeModifier ) {
	if ( maximum <= 0.0f || turning <= 0.0f || speed == 0.0f ) {
		return 0.0f;
	}
	if ( arc > 180.0f ) {
		arc -= 360.0f;
	} else if ( arc < -180.0f ) {
		arc += 360.0f;
	}
	const float scaled = arc * ( ( speed < 0.0f ? -speed : speed ) / maximum );
	const float limit  = turning * 1.5f;
	return ( scaled > limit ? limit : scaled < -limit ? -limit : scaled ) * ( timeModifier * 0.2f );
}
} // namespace jkx
