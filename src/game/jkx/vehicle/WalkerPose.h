#pragma once

class idAnimator;
class idAngles;
class idMat3;

namespace jkx {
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
