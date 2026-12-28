// Copyright (C) 2026 JKX
#pragma once
#include "../../ai/JediTactics.h"
#include "BoltPolicy.h"

// Raven Academy AI_Jedi.cpp, Jedi_CombatDistance, Jedi_Aggression and Jedi_ReCalcParryTime.
namespace jkx {

// Academy Jedi_CombatIdle excludes these before rolling for a taunt.
constexpr bool JediCanTauntJK3SP( int now, int rageUntil, int recoveryUntil, bool scepter, bool sithSword ) {
	return now >= rageUntil && now >= recoveryUntil && !scepter && !sithSword;
}

// Staff and dual users still perform the taunt and change aggression.
constexpr bool JediExtinguishTauntJK3SP( int style ) {
	return style != 6 && style != 7;
}

// Academy AI_Jedi.cpp, Jedi_InSpecialMove. Check healing before nearby enemies.
enum class twinOrder_t {
	HEAL,
	FOLLOW,
	RETREAT,
	HOLD
};

inline twinOrder_t KothosOrder( int skill, bool needsHeal, bool ready, float distanceSquared, bool clear,
								float threatSquared ) {
	if ( needsHeal && ready ) {
		return clear && distanceSquared <= 256 * 256 ? twinOrder_t::HEAL : twinOrder_t::FOLLOW;
	}
	const int danger = 128 + skill * 64;
	if ( threatSquared < danger * danger ) {
		return twinOrder_t::RETREAT;
	}
	return !clear || distanceSquared > 512 * 512 ? twinOrder_t::FOLLOW : twinOrder_t::HOLD;
}

constexpr int JediPowerScaleJK3( jk2::jediRank_t rank, int skill, bool kyleBoss, bool bossVsPlayer, bool master ) {
	if ( kyleBoss ) {
		return 4;
	}
	if ( bossVsPlayer ) {
		return 8 - skill * 2;
	}
	return JediPowerScale( rank, master );
}

inline bool JediGripFacingJK3( float yaw, float pitch ) {
	return yaw >= -20 && yaw <= 20 && pitch >= -30 && pitch <= 30;
}

// AI_Jedi.cpp Jedi_SaberBlockGo checks occupation after the first draw.
template<class Random>
inline const char *JediButterflyJK3( Random &random, bool fastClass, bool alora, int jumpCharge, bool occupied ) {
	if ( jumpCharge != 225 || !fastClass || random( 3 ) != 0 || occupied ) {
		return nullptr;
	}
	if ( alora && random( 3 ) == 0 ) {
		return "BOTH_ALORA_SPIN";
	}
	return random( 2 ) ? "BOTH_BUTTERFLY_LEFT" : "BOTH_BUTTERFLY_RIGHT";
}

// The incoming lateral offset is positive on the actor's right.
inline bool JediWallReleaseJK3( int side, float rightDot, int elapsed, int remaining ) {
	return side * rightDot > 0.0f && elapsed > 400 && remaining > 400;
}

constexpr bool JediHasOffhandJK3( int style, int bladeIndex, bool equipped, bool active ) {
	return style == 6 && bladeIndex == 8 && equipped && active;
}

constexpr bool DestroyerEnrageJK3( bool alreadyActive, bool charmed ) {
	return !alreadyActive && !charmed;
}

constexpr bool DestroyerCommitJK3( float distance, int now, int allyDelay ) {
	return now >= allyDelay && static_cast<int>( distance ) <= 32;
}

template<class Random>
inline int JediReCalcParryTimeJK3( Random &random, int skill, jk2::jediRank_t rank, bool fastClass,
								   jk2::jediDefense_t defense, int torsoRemaining, bool inFlight ) {
	if ( defense == jk2::jediDefense_t::DODGE || defense == jk2::jediDefense_t::CARTWHEEL ) {
		return torsoRemaining;
	}
	if ( inFlight ) {
		return ( 1 + random( 3 ) ) * 50;
	}
	const int baseTime = JediRankParryTime( random,
											skill == 0	 ? 400
											: skill == 1 ? 200
														 : 100,
											rank, fastClass, defense );
	switch ( defense ) {
		case jk2::jediDefense_t::DUCK:
		case jk2::jediDefense_t::DUCK_PARRY:
			return baseTime + 250;
		case jk2::jediDefense_t::JUMP:
		case jk2::jediDefense_t::JUMP_PARRY:
			return baseTime + 400;
		case jk2::jediDefense_t::FORCE_JUMP:
			return baseTime + 300;
		case jk2::jediDefense_t::OTHER:
			return baseTime + 50;
		default:
			return baseTime;
	}
}
}

namespace jkx {
inline int JediLockPressChanceJK3( int rank, bool boss, bool elite, bool shadowOrFencer ) {
	return boss ? 20 : elite ? 10 : shadowOrFencer ? 5 : rank;
}

template<class Random> inline bool JediStartBackOffJK3( Random &random, int rank ) {
	return random( rank + 4 ) - 3 > jk2::RANK_CREWMAN;
}
}

namespace jkx {
constexpr int JediSaberStyleJK3( int current, int requested, int known, int fixed ) {
	const int style = fixed ? fixed : requested < 1 ? 1 : requested > 7 ? 7 : requested;
	return known & ( 1 << style ) ? style : current;
}
}
