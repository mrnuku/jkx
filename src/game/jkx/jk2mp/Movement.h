#pragma once
#include "../gamesys/Jump.h"

namespace jkx {
// Raven JK2MP bg_pmove.c, PM_CheckJump. The caller integrates velocity with Q4 physics.
constexpr float normalJumpVelocity = 225.0f;

enum class jumpMove_t {
	None,
	FlipForward,
	FlipBack,
	FlipRight,
	FlipLeft,
	ForceForward,
	ForceBack,
	ForceRight,
	ForceLeft,
	Backflip
};

inline jumpMove_t JumpForDirection( int rank, int forward, int right, bool lateral, float speed ) {
	if ( forward ) {
		return forward > 0 ? jumpMove_t::FlipForward : jumpMove_t::FlipBack;
	}
	if ( right ) {
		return right > 0 ? jumpMove_t::FlipRight : jumpMove_t::FlipLeft;
	}
	if ( rank > 1 ) {
		if ( speed > 150 ) {
			return lateral ? jumpMove_t::ForceRight : jumpMove_t::ForceForward;
		}
		if ( speed < -150 ) {
			return lateral ? jumpMove_t::ForceLeft : jumpMove_t::ForceBack;
		}
	}
	return jumpMove_t::None;
}

inline const char *JumpClip( jumpMove_t move ) {
	if ( move == jumpMove_t::Backflip ) {
		return "BOTH_FLIP_BACK1";
	}
	if ( move < jumpMove_t::FlipForward || move > jumpMove_t::ForceLeft ) {
		return nullptr;
	}
	const bool flip		 = move <= jumpMove_t::FlipLeft;
	const int  direction = int( move ) - int( flip ? jumpMove_t::FlipForward : jumpMove_t::ForceForward );
	return DirectionalJumpClip( direction == 0	 ? 1
								: direction == 1 ? -1
												 : 0,
								direction == 2	 ? 1
								: direction == 3 ? -1
												 : 0,
								true, flip );
}

inline float ForceJumpVelocity( int rank, float height, float speed, bool held, int now, int &power, int &drainTime,
								bool &levitating ) {
	static const float limits[]	   = { 32, 96, 192, 384 };
	static const float strengths[] = { 0, 420, 590, 840 };
	if ( rank < 1 || rank > 3 || speed <= 0 || height < 0 ) {
		return speed;
	}
	if ( levitating && drainTime < now ) {
		power	  = power >= 5 ? power - 5 : 0;
		drainTime = now + ( rank >= 2 ? 300 : 200 );
	}
	if ( height >= limits[ rank ] || ( height > limits[ 0 ] && ( !held || !power ) ) ) {
		return speed > normalJumpVelocity ? normalJumpVelocity : speed;
	}
	if ( height > limits[ 0 ] ) {
		levitating = true;
	}
	return normalJumpVelocity + ( limits[ rank ] - height ) / limits[ rank ] * strengths[ rank ] / 10;
}
}
