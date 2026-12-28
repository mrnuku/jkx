// Copyright (C) 2026 JKX
#pragma once

class idActor;

namespace jkx {
void CaptiveScreamJK3SP( idActor &victim );

// Rancor_Attack backs out of a grab that would overshoot. That command
// can arrive without a navigation goal. PM_Footsteps never requests a run.
constexpr const char *RancorGaitJK3SP( bool moving, bool backStep ) {
	return backStep ? "BOTH_WALKBACK1" : moving ? "BOTH_WALK1" : "idle";
}

// Rancor_Attack and Wampa_Attack check TIMER_Exists before their
// closing TIMER_Done2. An expired attack consumes this selection tick.
template<class Args> constexpr bool BeastAttackReadyJK3SP( Args &args, int now ) {
	int deadline = 0;
	if ( !args.GetInt( "attacking", "0", deadline ) ) {
		return true;
	}
	if ( deadline < now ) {
		args.Delete( "attacking" );
	}
	return false;
}

// Wampa_Pain stores the attacker as lastEnemy before accepting it, unlike
// Rancor_Pain which remembers the previous enemy for the first sniff.
constexpr bool BeastResetSniffOnPainJK3SP( bool wampa, bool accepted ) {
	return accepted && !wampa;
}

constexpr bool BeastSecondPainJK3SP( bool wampa, bool held, int roll ) {
	return wampa ? roll == 0 : held;
}

// NPC_Rancor_Pain checks the script latch before clearing confusion or
// changing enemies. NPC_Wampa_Pain has its own captive release path.
template<class Args> constexpr bool BeastIgnorePainJK3SP( bool wampa, const Args &args, bool breathing ) {
	return !wampa && ( args.GetBool( "ignore_pain" ) || breathing );
}

enum class rancorProbe_t {
	ABANDON,
	SEEK,
	STRIKE
};

// A flush hit on the intended brush is a zero-range strike. Only an
// overlap at the start of the sweep invalidates the probe.
constexpr rancorProbe_t RancorProbeJK3SP( bool startSolid, float fraction, bool intended ) {
	return startSolid ? rancorProbe_t::ABANDON : fraction < 1 && intended ? rancorProbe_t::STRIKE : rancorProbe_t::SEEK;
}

enum class rancorObstacle_t {
	CLEAR,
	START,
	TRACK,
	EXPIRE
};

constexpr rancorObstacle_t RancorObstacleJK3SP( bool blocked, bool ignoring, bool timed, bool elapsed ) {
	if ( !blocked || ignoring ) {
		return rancorObstacle_t::CLEAR;
	}
	return !timed ? rancorObstacle_t::START : elapsed ? rancorObstacle_t::EXPIRE : rancorObstacle_t::TRACK;
}

// Rancor_Attack and Wampa_Attack switch on the current pose again for
// attack_dmg2. A pending second hit cannot fire a different single-hit move.
template<class PoseTest> constexpr bool BeastSecondContactJK3SP( bool wampa, const PoseTest &playing ) {
	return wampa ? playing( "BOTH_ATTACK1" ) || playing( "BOTH_ATTACK2" )
				 : playing( "BOTH_MELEE2" ) || playing( "BOTH_ATTACK3" );
}

// Raven admits head and waist on rancor bites one level before wampa slashes.
constexpr bool BeastFullCutJK3SP( bool wampa, int level ) {
	return level >= ( wampa ? 4 : 3 );
}

// The second swallow contact only retries a kill that failed at the first contact.
constexpr bool RancorSwallowCutJK3SP( bool first, int health ) {
	return first || health > 0;
}

constexpr bool ReplaceSwallowedJK3SP( bool wampa, bool clearingMouth, bool sameVictim ) {
	return !wampa && clearingMouth && !sameVictim;
}

// NPC_BSWampa_Default checks voluntary release first. A pain interruption
// can drop even a dead captive before the usual corpse inspection expires.
constexpr bool WampaWaitToDropJK3SP( bool voluntary, bool pastDropFrame, bool pain, bool inspectingCorpse ) {
	return voluntary ? !pastDropFrame : !pain && inspectingCorpse;
}

// Rancor_Combat and NPC_BSWampa_Default share the last 100 ms of the
// sniff timer. It outlives the clip and must not restart a blocked drop.
constexpr bool BeastSniffActiveJK3SP( int now, int deadline ) {
	return deadline > 0 && deadline >= now;
}
}
