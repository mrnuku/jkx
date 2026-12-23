#pragma once

namespace jkx {
// Raven PM_SetLegsAnimTimer / PM_SetTorsoAnimTimer reserve -1 for an
// intentional infinite hold. Zero releases only the requested channel.
constexpr int AnimationHoldDeadline( int now, int duration ) {
	return duration <= 0 ? duration : now + duration;
}

constexpr bool AnimationHoldActive( int now, int deadline ) {
	return deadline == -1 || deadline > now;
}

constexpr int AnimationTimeLeft( int now, int deadline ) {
	return deadline == -1 ? -1 : deadline > now ? deadline - now : 0;
}

struct animationHold_t {
	int upper;
	int lower;

	constexpr animationHold_t Set( int now, int duration, bool torso, bool legs ) const {
		const int deadline = AnimationHoldDeadline( now, duration );
		return { torso ? deadline : upper, legs ? deadline : lower };
	}

	constexpr animationHold_t Pending( int now ) const {
		return { AnimationHoldActive( now, upper ) ? upper : 0, AnimationHoldActive( now, lower ) ? lower : 0 };
	}

	constexpr bool Done( ) const {
		return upper == 0 && lower == 0;
	}
};

// Academy NPC_SetAnim strips only the protected part of a request. Another
// locked move can advance the sequence and death can interrupt it.
constexpr bool CanReplaceLockedAnimation( bool alive, bool timed, bool locked, bool nextLocked ) {
	return !alive || !timed || !locked || nextLocked;
}
} // namespace jkx
