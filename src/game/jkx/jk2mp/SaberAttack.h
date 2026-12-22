#pragma once
#include "../mp/SaberInput.h"

namespace jkx {
// Raven CODE-mp/game/bg_saber.c PM_irand_timesync uses Q_random's
// low 16 bits after advancing the command seed. The top bound is exclusive.
constexpr int SaberCommandIndex( int seed, int count ) {
	return ( ( seed & 0xffff ) * count ) >> 16;
}

constexpr float saberLungeSpeed = 150.0f;

// PM_CheckJump converts an active basic cut on takeoff. The separate
// PM_SaberAttackForMovement path can begin a flip during normal ascent.
constexpr bool SaberJumpAttack( int style, saberMoveName_t move, int elapsed, bool jumped, int forward, int right,
								float verticalSpeed ) {
	if ( move == LS_READY ) {
		return style == 2 && forward > 0 && !right && verticalSpeed > 100.0f;
	}
	return jumped && move >= LS_A_TL2BR && move <= LS_A_T2B && elapsed >= 0 && elapsed < 500 &&
		   ( style == 2 || ( style == 3 && forward > 0 ) );
}

constexpr float SaberFlipSpeed( float height ) {
	const float speed = 400.0f + height * 1.5f;
	return speed < 200.0f ? 200.0f : speed > 400.0f ? 400.0f : speed;
}

constexpr saberMoveName_t NeutralSaberAttack( int seed ) {
	return static_cast<saberMoveName_t>( LS_A_TL2BR + SaberCommandIndex( seed, LS_A_T2B - LS_A_TL2BR ) );
}

constexpr saberMoveName_t NeutralCommandJK2MP( int commandTime, int style ) {
	// PM_SaberKataDone already advanced pm->cmd.serverTime at medium
	// and strong, even for an empty chain. Only Q_random's low bits
	// reach the draw. Keep the actual usercmd clock intact for replay.
	unsigned seed = 69069u * static_cast<unsigned>( commandTime ) + 1u;
	if ( style >= 2 ) {
		seed = 69069u * seed + 1u;
	}
	return NeutralSaberAttack( static_cast<int>( seed & 0xffffu ) );
}
}
