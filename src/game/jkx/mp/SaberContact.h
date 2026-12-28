// Copyright (C) 2026 JKX
#pragma once

#include "../weapon/SaberLock.h"

namespace jkx {
// A committed windup changes phase on the first simulation tick at
// or after its animation deadline, even when the snapshot arrives late.
constexpr int SaberStrikeTick( int end, int now, int tick ) {
	return end > now || tick <= 0 ? 0 : now - ( now - end ) / tick * tick;
}

// A predicted cut can already own the legs when replay reaches an
// earlier moving command. Respect the original windup's leg ownership.
constexpr bool SaberLegCommand( int tick, int windup, int strike, bool fullWindup ) {
	return windup >= 0 && tick >= windup && tick <= strike && ( tick == strike || !fullWindup );
}

// A snapshot pose can seed the very first replayed sweep. Earlier
// prediction passes and gaps in the command stream cannot.
constexpr bool SaberSweepContinuous( int previous, int snapshot, int tick, int step ) {
	return previous >= 0 && previous >= snapshot && step > 0 && tick - previous == step;
}

enum class saberContact_t {
	MISS,
	HIT,
	BODY_PARRY,
	CLASH
};

// CheckSaberDamage resolves the current ray before moving samples.
// FirstBodyContact gives a guard the tie on that ray.
constexpr bool SaberReplayIntercept( saberContact_t prior, float bodyFraction, float guardFraction ) {
	return guardFraction >= 0.0f && guardFraction < 1.0f &&
		   ( prior == saberContact_t::MISS || ( prior == saberContact_t::HIT && guardFraction <= bodyFraction ) );
}

constexpr bool SaberRecoil( saberContact_t contact, int damage, int style ) {
	return contact == saberContact_t::BODY_PARRY ? damage > 5 : contact == saberContact_t::CLASH && style < 3;
}

// A veto covers the initiating command even if the windup has already
// advanced into a strike. It cannot cancel a later press or a server reaction.
constexpr bool SaberAttackDenied( bool rejected, int incoming, int command, int attack ) {
	return rejected && incoming <= LS_READY && attack >= 0 && command >= attack;
}

// A late predicted recovery can start after its authoritative snapshot.
// Only the same overlapping return or transition can correct that clock.
constexpr bool SaberRecoveryCorrection( int incoming, int end, saberMoveName_t current, int localStart,
										bool academy = false ) {
	return incoming == current && current >= LS_R_TL2BR && current <= ( academy ? LS_H1_BL : LS_T1_BL__L ) &&
		   end > localStart;
}

// A confirmed clash can change the return quadrant of the same cut.
// Do not let a previous cut or an intervening attack own this recovery.
constexpr bool SaberStrikeCorrection( int incoming, int start, saberMoveName_t current, int localStart, int strikeStart,
									  bool academy = false ) {
	const int last = academy ? LS_H1_BL : LS_T1_BL__L;
	return strikeStart >= 0 && start >= strikeStart && start < localStart && current >= LS_R_TL2BR && current <= last &&
		   incoming >= LS_R_TL2BR && incoming <= last;
}

// A delayed remote guard can revise a miss or later body hit from
// the currently held cut or that same cut's ordinary return.
constexpr bool SaberReplayOwnsCut( saberMoveName_t strike, int start, saberMoveName_t current, int currentStart,
								   int recoveryStart, int tick ) {
	if ( start > tick || strike < LS_A_TL2BR || strike > LS_A_T2B ) {
		return false;
	}
	return ( current == strike && currentStart == start ) ||
		   ( current >= LS_R_TL2BR && current <= LS_R_T2B && recoveryStart == start && tick < currentStart );
}

// JK2MP PM_WeaponLightsaber, BLOCKED_ATK_BOUNCE. Releasing attack
// returns from the incoming quadrant, including the special overhead case.
constexpr saberMoveName_t SaberBounceReturn( saberQuadrant_t start ) {
	if ( start == SABER_T ) {
		return LS_R_BL2TR;
	}
	if ( start < SABER_T ) {
		return static_cast<saberMoveName_t>( LS_R_TL2BR + start - SABER_BR );
	}
	return static_cast<saberMoveName_t>( LS_R_BR2TL + start - SABER_TL );
}
} // namespace jkx
