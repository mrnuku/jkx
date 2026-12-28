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

// Raven's JK2MP CheckSaberDamage throttles idle cuts to limit network traffic
// from hit events. The interval belongs to the trace, even if it misses.
// CheckSaberDamage uses a strict deadline even on a missed idle trace.
constexpr bool SaberIdleTraceDue( int time, int &idleWound ) {
	if ( idleWound >= time ) {
		return false;
	}
	idleWound = time + 200;
	return true;
}

constexpr bool UnblockableCut( saberMoveName_t move ) {
	return move == LS_A_BACK || move == LS_A_BACK_CR || move == LS_A_BACKSTAB || move == LS_A_JUMP_T__B_;
}

// BG_SaberInAttack includes the seven basic cuts and all seven MP specials.
// CheckSaberDamage can still take an idle sample during attack cooldown.
constexpr int SaberTraceDamage( saberMoveName_t move, int style, int time, int attackWound, int &idleWound ) {
	if ( move >= LS_A_TL2BR && move <= LS_A_FLIP_SLASH && attackWound < time ) {
		return style == 3 ? 100 : style == 2 ? 60 : 35;
	}
	return SaberIdleTraceDue( time, idleWound ) ? 5 : 0;
}

constexpr int SaberBodyDamage( saberMoveName_t move, int damage, bool noOffense ) {
	if ( !damage ) {
		return 0;
	}
	if ( UnblockableCut( move ) ) {
		damage += move == LS_A_JUMP_T__B_ ? 40 : 20;
	}
	return noOffense && damage > 5 ? damage * 3 / 2 : damage;
}

constexpr int SaberWoundUntil( int time, bool blocked ) {
	return time + ( blocked ? 300 : 100 );
}

constexpr int SaberBlockUntil( int time, int defense ) {
	return time + 350 - defense * 100;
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

// CheckSaberDamage applies the second wound only after a failed lock.
// A body parry and an idle blade do not impose it.
constexpr bool SaberClashWound( saberContact_t contact, int damage, int style, int defense ) {
	return contact == saberContact_t::CLASH && damage > 5 && defense <= style;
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

// WP_SaberDamageForTrace retries without the saber hull when the blades miss the collision distance.
constexpr bool NeedsGuardSweep( float separation, int skill, bool realistic ) {
	return separation >= ( 4 + skill ) * 2 || ( realistic && separation > 6.0f );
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

// Replay the recorded decision without applying damage or emitting a second reaction.
struct saberTraceCommand_t {
	int				time;
	saberMoveName_t move;
	int				style;
	saberContact_t	contact;

	constexpr int Replay( int &idleWound, int &attackWound, int &blockTime, int defense ) const {
		const int damage = SaberTraceDamage( move, style, time, attackWound, idleWound );
		if ( damage && contact != saberContact_t::MISS ) {
			attackWound = SaberWoundUntil( time, contact != saberContact_t::HIT );
			if ( SaberRecoil( contact, damage, style ) ) {
				blockTime = SaberBlockUntil( time, defense );
			}
		}
		return damage;
	}
};

// An idle touch cannot claim the opposing strike's lock attempt.
constexpr bool SaberLockTrace( float damage, bool reciprocal, float earlierDamage ) {
	return damage > 5 && ( !reciprocal || earlierDamage <= 5 );
}

// CheckSaberDamage uses one-based rolls. A superior defender gets a
// second chance on a blocked body trace only when the first roll fails.
template<class Draw> bool SaberLockChance( bool bodyParry, int offense, int otherOffense, Draw draw ) {
	if ( !bodyParry ) {
		return draw( 10 ) < 9;
	}
	if ( otherOffense - offense > 1 && draw( 10 ) < 9 ) {
		return true;
	}
	return draw( 10 ) < 3;
}

// WP_SaberCanBlock uses inclusive, one-based draws. A second draw is
// consumed only for a medium attack against rank two on the low branch.
template<class Draw> bool SaberDefenseCheck( int strength, int defense, Draw draw ) {
	if ( strength == 3 ) {
		return defense >= 3 && draw( 10 ) >= 3;
	}
	if ( strength == 2 && draw( 10 ) < 3 ) {
		return defense >= 3 || ( defense == 2 && draw( 10 ) >= 5 );
	}
	return defense > 0;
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

// WP_SabersCheckLock tests each attack direction on both actors in order.
// A recognized cut against the wrong quadrant stops the search.
inline saberMoveName_t DuelLockLead( saberMoveName_t a, saberMoveName_t b ) {
	const saberMoveName_t cuts[] = { LS_A_T2B, LS_A_TR2BL, LS_A_TL2BR, LS_A_L2R, LS_A_R2L };
	for ( saberMoveName_t cut : cuts ) {
		if ( a == cut || b == cut ) {
			return cut;
		}
	}
	return LS_NONE;
}

inline bool DuelLockOpponent( saberMoveName_t lead, saberMoveName_t other, bool wide ) {
	if ( wide || lead == LS_A_T2B ) {
		return true;
	}
	switch ( lead ) {
		case LS_A_TR2BL:
			return other == lead || other == LS_A_BR2TL || other == LS_PARRY_UL || other == LS_PARRY_LR;
		case LS_A_TL2BR:
			return other == lead || other == LS_A_BL2TR || other == LS_PARRY_UR || other == LS_PARRY_LL;
		case LS_A_L2R:
			return other == LS_A_TL2BR || other == LS_PARRY_UR || other == LS_PARRY_LR;
		case LS_A_R2L:
			return other == LS_A_TR2BL || other == LS_PARRY_UL || other == LS_PARRY_LL;
		default:
			return false;
	}
}

// PM_SaberLockBreak records the losing guard from the winner's orientation.
// The remaining three-bit release codes distinguish these from the four breaks.
constexpr int duelKnockdown = 5;

constexpr int DuelLoss( saberLockPose_t winner ) {
	return winner == LOCK_CW ? 6 : winner == LOCK_CCW ? 7 : duelKnockdown;
}

// ClientThink_real accumulates three rising edges per PM_SaberLocked advance.
inline int SaberLockPressure( bool attack, bool &pressed, int &hits, int offense ) {
	const bool tap = attack && !pressed;
	pressed		   = attack;
	if ( tap ) {
		++hits;
	}
	if ( hits < 3 ) {
		return -1;
	}
	hits -= 3;
	return offense + 1;
}

// The lower entity resolves the contest in its Think. The second player
// contributes the button sampled in its previous Think.
constexpr int LockTapTime( int now, int tick, int actor, int partner ) {
	return actor < partner ? now : now + tick;
}

// A Push contributes two hits per rank. Consume at most one advance
// per simulation tick, including pressure left in the snapshot.
inline int PredictLockBreak( saberLockPose_t pose, int frames, int frame, int hits, int offense, const int *taps,
							 int count, int now, int deadline, int snapshot, int tick, int pushTime, int pushHits ) {
	if ( tick <= 0 ) {
		return 0;
	}
	int edge = 0;
	for ( int time = snapshot + tick; time <= now && time < deadline; time += tick ) {
		if ( time == pushTime ) {
			hits += pushHits;
		}
		while ( edge < count && taps[ edge ] <= time ) {
			++hits;
			++edge;
		}
		bool	  pressed  = false;
		const int pressure = SaberLockPressure( false, pressed, hits, offense );
		int		  ignored  = 0;
		if ( AdvanceLockFrame( pose, pressure, frames, frames, frame, ignored ) ) {
			return time;
		}
	}
	return 0;
}

constexpr bool SaberLockDistance( float distanceSquared ) {
	return distanceSquared >= 64 && distanceSquared <= 6400;
}

// Raven JK2MP WP_SabersCheckLock. A normal free-for-all has no paired contests.
constexpr bool SaberLockMode( bool tournament, bool mutualDuel ) {
	return tournament || mutualDuel;
}

// The SP broken-guard and knockaway finishers drop a loose hilt.
// JK2MP keeps the saber equipped, even on a broken parry.
constexpr bool CanDropHeldSaber( bool multiplayer ) {
	return !multiplayer;
}
}
