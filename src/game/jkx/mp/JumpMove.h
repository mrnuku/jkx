// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
static constexpr float jumpHeightsMP[] = { 32, 96, 192, 384 };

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
	Backflip,
	WallFlipBack,
	WallFlipLeft,
	WallFlipRight,
	WallRunLeft,
	WallRunRight,
	DismountLeft,
	DismountRight,
	StopLeft,
	StopRight,
	// Append only. predictionState_t keeps the existing five-bit
	// movement identity and original start time for rolls too.
	RollForward,
	RollBack,
	RollLeft,
	RollRight,
	WallRunUp,
	WallRunEnd,
	WallRunAlt,
	ReboundForward,
	ReboundBack,
	ReboundLeft,
	ReboundRight,
	AerialLeft,
	AerialRight
};
static_assert( int( jumpMove_t::AerialRight ) == 31 );

constexpr bool AerialMP( jumpMove_t move ) {
	return move == jumpMove_t::AerialLeft || move == jumpMove_t::AerialRight;
}

constexpr bool InReboundMP( jumpMove_t move ) {
	return move >= jumpMove_t::ReboundForward && move <= jumpMove_t::ReboundRight;
}

// These Academy moves explicitly post EV_JUMP without setting the native
// physics jump flag. A continuing pose is not a new event.
constexpr bool JumpMoveVoiceMP( bool academy, jumpMove_t move, int start, int snapshot ) {
	return academy && start == snapshot &&
		   ( InReboundMP( move ) || AerialMP( move ) || move == jumpMove_t::WallRunAlt ||
			 move == jumpMove_t::WallRunEnd );
}

constexpr bool InVerticalWallMoveMP( jumpMove_t move ) {
	return move >= jumpMove_t::WallRunUp && move <= jumpMove_t::ReboundRight;
}

static_assert( int( jumpMove_t::StopRight ) == 18 && int( jumpMove_t::RollRight ) < 32 );

constexpr bool InRollMP( jumpMove_t move ) {
	return move >= jumpMove_t::RollForward && move <= jumpMove_t::RollRight;
}
}
