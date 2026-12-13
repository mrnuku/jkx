#pragma once
#include "../weapon/SaberMoveData.h"

namespace jkx {
// Raven CODE-mp/game/bg_saber.c PM_irand_timesync uses Q_random's
// low 16 bits after advancing the command seed. The top bound is exclusive.
constexpr int SaberCommandIndex( int seed, int count ) {
	return ( ( seed & 0xffff ) * count ) >> 16;
}

constexpr float saberLungeSpeed = 150.0f;

// PmoveSingle clears all input for the rear and aerial attacks. The
// lunge drives forward until the last 500 ms of its leg animation.
constexpr bool SpecialSaberInput( saberMoveName_t move, int start, int end, int now, int &forward ) {
	if ( move < LS_A_BACKSTAB || move > LS_A_FLIP_SLASH || now <= start || now >= end ) {
		return false;
	}
	forward = move == LS_A_LUNGE && end - now > 500 ? 127 : 0;
	return true;
}

// PM_CanBackstab tests a client hull behind the player independently
// of SP look targets, team preference and the local camera.
constexpr saberMoveName_t RearSaberAttack( int style, bool crouch, bool clientHit ) {
	if ( !clientHit ) {
		return LS_NONE;
	}
	if ( style == 1 ) {
		return LS_A_BACKSTAB;
	}
	return crouch ? LS_A_BACK_CR : LS_A_BACK;
}

constexpr saberMoveName_t NeutralSaberAttack( int seed ) {
	return static_cast<saberMoveName_t>( LS_A_TL2BR + SaberCommandIndex( seed, LS_A_T2B - LS_A_TL2BR ) );
}
}
