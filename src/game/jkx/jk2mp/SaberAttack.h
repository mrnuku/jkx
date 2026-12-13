#pragma once
#include "../weapon/SaberMoveData.h"

namespace jkx {
// Raven CODE-mp/game/bg_saber.c PM_irand_timesync uses Q_random's
// low 16 bits after advancing the command seed. The top bound is exclusive.
constexpr int SaberCommandIndex( int seed, int count ) {
	return ( ( seed & 0xffff ) * count ) >> 16;
}

constexpr saberMoveName_t NeutralSaberAttack( int seed ) {
	return static_cast<saberMoveName_t>( LS_A_TL2BR + SaberCommandIndex( seed, LS_A_T2B - LS_A_TL2BR ) );
}
}
