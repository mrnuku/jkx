#pragma once

namespace jkx {

constexpr float SEEKER_RADIUS		 = 1024.0f;
constexpr float SEEKER_BEST_DISTANCE = SEEKER_RADIUS * SEEKER_RADIUS + 1.0f;

constexpr bool SeekerCandidateSP( bool friendly, bool neutral, float distanceSquaredXY, float best ) {
	return !friendly && !neutral && distanceSquaredXY <= best;
}

constexpr bool SeekerStrafeSP( float fraction ) {
	return fraction > 0.9f;
}

constexpr float SeekerHeightSP( float velocity, float difference ) {
	return difference >= -2.0f && difference <= 2.0f ? velocity
													 : ( velocity + ( difference < -24.0f  ? -24.0f
																	  : difference > 24.0f ? 24.0f
																						   : difference ) ) *
														   0.5f;
}

enum class seekerHunt_t {
	HOLD,
	STRAFE,
	ADVANCE,
	ROUTE
};

constexpr seekerHunt_t SeekerHuntSP( bool chase, bool visible, int standTime, int now, float distanceSquaredXY ) {
	if ( !chase ) {
		return seekerHunt_t::HOLD;
	}
	if ( standTime < now && visible ) {
		return seekerHunt_t::STRAFE;
	}
	if ( distanceSquaredXY <= 80.0f * 80.0f ) {
		return seekerHunt_t::HOLD;
	}
	return visible ? seekerHunt_t::ADVANCE : seekerHunt_t::ROUTE;
}

}
