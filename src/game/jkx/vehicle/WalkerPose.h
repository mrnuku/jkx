// Copyright (C) 2026 JKX
#pragma once

class idAnimator;
class idAngles;
class idMat3;

namespace jkx {
// Both campaign AT-ST rigs turn their feet independently of the cockpit.
constexpr float WalkerTravelYawSP( float delta, bool backwards ) {
	if ( delta < -150 || delta > 150 ) {
		return 0;
	}
	const float travel = delta < -60 ? -60 : delta > 60 ? 60 : delta;
	return backwards ? -travel : travel;
}

constexpr float WalkerTargetStepSP( float delta, bool horizontal, float travelDelta ) {
	const float rate = horizontal && travelDelta >= -150 && travelDelta <= 150 ? 5 : 10;
	return delta < -rate ? -rate : delta > rate ? rate : delta;
}

constexpr int WalkerTurnClipSP( float difference, bool moving, bool standing ) {
	return moving || !standing ? 0 : difference > 45 ? 1 : difference < -45 ? -1 : 0;
}

constexpr float WalkerLegStepSP( float difference, bool turning, float progress ) {
	const float excess = difference > 50 ? difference - 50 : difference < -50 ? difference + 50 : 0;
	if ( turning ) {
		return excess + difference * progress;
	}
	if ( excess != 0 ) {
		return excess;
	}
	return difference > 5 ? 5 : difference < -5 ? -5 : difference;
}

enum class walkerGait_t {
	OPEN,
	STAND,
	REVERSE,
	WALK,
	RUN
};

// Both WalkerNPC variants suppress very small reverse movements. A walker
// at the walking cap still runs if its pilot released the walk button.
constexpr walkerGait_t WalkerStrideJK3( float speed, float maximum, bool walking, bool occupied ) {
	const float fraction = maximum > 0.0f ? speed / maximum : 0.0f;
	if ( fraction > 0.0f ) {
		return walking || fraction < 0.275f ? walkerGait_t::WALK : walkerGait_t::RUN;
	}
	if ( fraction < -0.018f ) {
		return walkerGait_t::REVERSE;
	}
	return occupied ? walkerGait_t::STAND : walkerGait_t::OPEN;
}

constexpr int WalkerBlendJK3( walkerGait_t stride ) {
	if ( stride == walkerGait_t::REVERSE ) {
		return 500;
	}
	return stride == walkerGait_t::WALK || stride == walkerGait_t::RUN ? 300 : 600;
}

idMat3 WalkerPoseJK3( idAnimator &animator, const idAngles &angles );
void WalkerGaitJK3( idAnimator &animator, float speed, float maximum, bool walking, bool occupied );
} // namespace jkx
