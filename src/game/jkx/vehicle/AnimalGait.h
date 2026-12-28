// Copyright (C) 2026 JKX
#pragma once
class idAnimator;

namespace jkx {
enum class animalGait_t {
	IDLE,
	WALK,
	RUN,
	TURBO,
	REVERSE
};

constexpr animalGait_t AnimalStrideJK3( float speed, float maximum, bool walking, bool turbo, bool rider ) {
	const float fraction = maximum > 0.0f ? speed / maximum : 0.0f;
	// Raven disabled the reverse rider branch, including its forced weapon change.
	if ( fraction < -0.01f && !rider ) {
		return animalGait_t::REVERSE;
	}
	if ( fraction <= 0.0f ) {
		return animalGait_t::IDLE;
	}
	if ( turbo ) {
		return animalGait_t::TURBO;
	}
	return walking || fraction <= 0.275f ? animalGait_t::WALK : animalGait_t::RUN;
}

constexpr const char *AnimalClipJK3( animalGait_t gait ) {
	switch ( gait ) {
		case animalGait_t::WALK:
			return "BOTH_VT_WALK_FWD";
		case animalGait_t::RUN:
			return "BOTH_VT_RUN_FWD";
		case animalGait_t::TURBO:
			return "BOTH_VT_TURBO";
		case animalGait_t::REVERSE:
			return "BOTH_VT_WALK_REV";
		default:
			return "BOTH_VT_IDLE1";
	}
}

constexpr const char *AnimalRiderGaitJK3( float speed, float maximum, bool walking, bool turbo ) {
	return AnimalClipJK3( AnimalStrideJK3( speed, maximum, walking, turbo, true ) );
}

constexpr int AnimalBlendJK3( animalGait_t gait ) {
	return gait == animalGait_t::REVERSE ? 600 : gait == animalGait_t::TURBO ? 50 : 300;
}

void AnimalGaitJK3( idAnimator &animator, float speed, float maximum, bool walking, bool turbo );
} // namespace jkx
