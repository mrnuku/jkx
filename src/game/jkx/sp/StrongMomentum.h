// Copyright (C) 2026 JKX
#pragma once

#include "../jk3sp/weapon/SaberCombat.h"
#include "../ai/JediTactics.h"
#include "../weapon/SaberOffense.h"
#include "../common/gamesys/Animation.h"

namespace jkx {

inline bool StrongAttackMomentum( const idAnimator &animator, const idAnimBlend &torso, saberMoveName_t move, int style,
								  bool academy ) {
	const char *clip	  = torso.AnimFullName( );
	const int	remaining = Max( 0, torso.GetEndTime( ) - gameLocal.time );
	const int	length	  = NominalAnimLength( animator, torso.AnimNum( ) );
	const int	power	  = academy ? SaberPowerJK3( move, style, length - remaining, remaining )
									: PowerLevelForSaberAnim( clip, SaberInSpecialAttack( clip ), gameLocal.time,
															  torso.GetStartTime( ), torso.GetEndTime( ) );
	// A pain pose can already have replaced the attack while saberMove
	// still names it. Momentum belongs only to a matching torso animation.
	const bool matches = move != LS_NONE && jkxSaberMoveController::Clip( move, style ).Icmp( clip ) == 0;
	return jk2::CheckForStrongAttackMomentum( move, power, matches, length, remaining );
}

} // namespace jkx
