// Copyright (C) 2026 JKX
#pragma once

#include "../weapon/JK2CombatPolicy.h"

namespace jk2 {
// Academy retains the callback but comments out the entire reaction.
constexpr bool OfficerLoss( bool outcast, int rank ) {
	return outcast && rank >= RANK_ENSIGN;
}

constexpr int TrooperAggression( int current, int change, bool friendly ) {
	const int low  = friendly ? 1 : 3;
	const int high = friendly ? 7 : 10;
	return current + change < low ? low : ( current + change > high ? high : current + change );
}

constexpr bool OfficerPanic( float enemyDistanceSquared, float officerDistanceSquared ) {
	return enemyDistanceSquared < 256 * 256 || officerDistanceSquared < 256 * 256;
}

constexpr int TrackingRadius( bool academy ) {
	return academy ? 100 : 16;
}

// Outcast checks the last collision even when NPC_MoveToGoal succeeded.
// Academy's steering can avoid a collision and still be making progress.
constexpr bool HoldAfterMove( bool academy, bool failed, bool hitEnemy, bool scripted ) {
	return !scripted && ( failed || ( !academy && hitEnemy ) );
}

constexpr bool ScoutWaiting( bool academy, int stick, int now ) {
	return !academy && stick > now;
}

constexpr bool StopDirectHunt( bool academy, bool visible, bool clearShot ) {
	return !academy && visible && clearShot;
}

constexpr bool StopScoutAtSight( bool academy, bool scout, bool stopAtLOS ) {
	return academy ? stopAtLOS : scout;
}

constexpr bool LastMemberApproaches( int index, int count, int morale ) {
	// A lone member takes the point man's branch first.
	return index > 0 && index == count - 1 && morale > count;
}

// NPC_CheckSurrender, Outcast SP. The armed actor's distance comparison in
// NPC_behavior.cpp rejects a nearby player unless the crosshair/pain test wins.
inline bool CanYieldWeapon( jkx::weapon_t weapon, int health, int maximumHealth, bool justShot, bool facingPlayer,
							float playerDistanceSquared, bool playerInPVS ) {
	if ( weapon == jkx::weapon_t::WP_NONE ) {
		return true;
	}
	if ( weapon == jkx::weapon_t::WP_ROCKET_LAUNCHER || weapon == jkx::weapon_t::WP_REPEATER ||
		 weapon == jkx::weapon_t::WP_FLECHETTE || weapon == jkx::weapon_t::WP_SABER ) {
		return false;
	}
	return health <= 25 && health < maximumHealth &&
		   ( justShot || ( facingPlayer && playerDistanceSquared >= 65536.0f && playerInPVS ) );
}

inline bool SurrenderToOpponent( int groupSize, bool armed, bool playerEnemy, bool activeSaber, int enemyGroupSize,
								 bool crosshairOnActor, bool saberEquipped, bool enemyFacing, float distanceSquared,
								 bool enemyInPVS ) {
	if ( groupSize != 1 ) {
		return false;
	}
	if ( playerEnemy ) {
		return crosshairOnActor || ( saberEquipped && enemyFacing && distanceSquared < 16384.0f && enemyInPVS );
	}
	return ( !armed || activeSaber || enemyGroupSize > 2 ) && enemyFacing && distanceSquared < 4096.0f && enemyInPVS;
}
inline bool CoverFireRecent( int now, int personalSight, int groupSight ) {
	return personalSight > 0 && now - personalSight < 10000 && now - groupSight < 10000;
}

inline bool CoverFireImpact( jkx::weapon_t weapon, bool alternate, int sightAge, float muzzleDistanceSquared,
							 float lastPositionDistanceSquared ) {
	const bool	explosive = weapon == jkx::weapon_t::WP_ROCKET_LAUNCHER || weapon == jkx::weapon_t::WP_FLECHETTE ||
							weapon == jkx::weapon_t::WP_THERMAL || weapon == jkx::weapon_t::WP_TRIP_MINE ||
							weapon == jkx::weapon_t::WP_DET_PACK ||
							( weapon == jkx::weapon_t::WP_REPEATER && alternate );
	const float minimum	  = explosive ? 256.0f : 128.0f;
	const float maximum	  = minimum * 2.0f;
	return muzzleDistanceSquared >= minimum * minimum &&
		   ( sightAge <= 5000 || lastPositionDistanceSquared <= maximum * maximum );
}

// Outcast b_local.h. Marker spawn flags and the commander's search flags
// are separate fields with different bit assignments.
enum combatPointFlags_t {
	CP_ANY			  = 0,
	CP_COVER		  = 1,
	CP_CLEAR		  = 2,
	CP_FLEE			  = 4,
	CP_DUCK			  = 8,
	CP_NEAREST		  = 16,
	CP_AVOID_ENEMY	  = 32,
	CP_AVOID		  = 256,
	CP_APPROACH_ENEMY = 512,
	CP_CLOSEST		  = 1024,
	CP_FLANK		  = 2048,
	CP_SAFE			  = 16384,
	CP_RETREAT		  = 131072
};

} // namespace jk2

namespace jkx {
// AI_SetClosestBuddy includes the observer, with integer squared distances
// and a strict comparison. The first member less than one unit away wins.
constexpr bool ClosestSquadBuddy( float distanceSquared ) {
	return distanceSquared < 1.0f;
}

constexpr bool SquadShotSafe( weapon_t weapon, bool alternate, bool academy, float distanceSquared,
							  int stationaryTime ) {
	if ( distanceSquared >= 128 * 128 || ( academy && stationaryTime >= 5000 ) ) {
		return true;
	}
	return weapon != weapon_t::WP_ROCKET_LAUNCHER && !( alternate && weapon == weapon_t::WP_FLECHETTE ) &&
		   !( academy && weapon == weapon_t::WP_CONCUSSION && !alternate );
}

enum class enemyContact_t {
	ENGAGED,
	SCOUT,
	DISSOLVE
};

inline enemyContact_t SquadEnemyContact( int now, int lastSeen, bool academy ) {
	if ( lastSeen < now - 180000 ) {
		return enemyContact_t::DISSOLVE;
	}
	const int scoutDelay = academy ? 7000 : 10000;
	return lastSeen < now - scoutDelay ? enemyContact_t::SCOUT : enemyContact_t::ENGAGED;
}

} // namespace jkx

namespace jk2 {
// AI_ValidateGroupMember excludes these weapons among those carried by JKX infantry.
constexpr bool AllowsSquadWeapon( jkx::weapon_t weapon ) {
	return weapon != jkx::weapon_t::WP_SABER && weapon != jkx::weapon_t::WP_THERMAL &&
		   weapon != jkx::weapon_t::WP_DISRUPTOR && weapon != jkx::weapon_t::WP_BOT_LASER &&
		   weapon != jkx::weapon_t::WP_MELEE;
}

inline int UnderFirePointFlags( jkx::weapon_t weapon, float distanceSquared, int health, int commanderRank,
								bool &retreat ) {
	int flags = CP_ANY;
	if ( weapon != jkx::weapon_t::WP_SABER ) {
		flags = CP_COVER;
	} else if ( distanceSquared < 256.0f * 256.0f ) {
		flags = CP_AVOID_ENEMY | CP_COVER | CP_AVOID | CP_RETREAT;
	}
	if ( health <= 10 && commanderRank < RANK_ENSIGN ) {
		flags |= CP_FLEE | CP_AVOID | CP_RETREAT;
	}
	retreat = commanderRank < RANK_ENSIGN && ( flags & CP_RETREAT );
	return flags;
}

inline int RetreatPointPass( float distanceSquared, bool cover, bool displaced, bool inPVS ) {
	if ( cover && displaced && !inPVS && distanceSquared < 2048.0f * 2048.0f ) {
		return 0;
	}
	if ( distanceSquared >= 512.0f * 512.0f ) {
		return 4;
	}
	if ( cover && displaced ) {
		return 1;
	}
	return cover ? 2 : 3;
}

inline int EnemyMorale( int health, jkx::weapon_t weapon ) {
	int morale = health < 10 ? 10 : ( health < 25 ? 5 : ( health < 50 ? 2 : 0 ) );
	switch ( weapon ) {
		case jkx::weapon_t::WP_SABER:
		case jkx::weapon_t::WP_THERMAL:
			return morale - 5;
		case jkx::weapon_t::WP_BRYAR_PISTOL:
			return morale + 3;
		case jkx::weapon_t::WP_DISRUPTOR:
			return morale + 2;
		case jkx::weapon_t::WP_REPEATER:
			return morale - 1;
		case jkx::weapon_t::WP_FLECHETTE:
			return morale - 2;
		case jkx::weapon_t::WP_ROCKET_LAUNCHER:
		case jkx::weapon_t::WP_DET_PACK:
			return morale - 10;
		case jkx::weapon_t::WP_TRIP_MINE:
			return morale - 3;
		case jkx::weapon_t::WP_STUN_BATON:
			return morale + 10;
		default:
			return morale;
	}
}

// ST_GetCPFlags. The retail low-morale branch calculates numGroup - morale
// and compares it with negative thresholds. It falls through to the random
// medium-level choice whenever morale is nonnegative and below numGroup.
template<class Random> int SquadPointFlags( bool imperialCommander, int morale, int members, Random &random ) {
	if ( imperialCommander || morale < 0 ) {
		return CP_CLEAR | CP_COVER | CP_AVOID | CP_SAFE | CP_RETREAT;
	}
	const int boost = morale - members;
	if ( boost > 20 ) {
		return CP_CLEAR | CP_FLANK | CP_APPROACH_ENEMY;
	}
	if ( boost > 15 ) {
		return CP_CLEAR | CP_CLOSEST | CP_APPROACH_ENEMY;
	}
	if ( boost > 10 ) {
		return CP_CLEAR | CP_APPROACH_ENEMY;
	}
	const int tactics[] = { CP_NEAREST, CP_APPROACH_ENEMY, CP_CLOSEST | CP_APPROACH_ENEMY,
							CP_FLANK | CP_APPROACH_ENEMY };
	return CP_CLEAR | CP_COVER | tactics[ random.RandomInt( 4 ) ];
}

inline int RelaxPointFlags( int flags ) {
	const int order[] = { CP_DUCK,	CP_NEAREST, CP_FLANK,		CP_SAFE,	CP_CLOSEST, CP_APPROACH_ENEMY,
						  CP_COVER, CP_CLEAR,	CP_AVOID_ENEMY, CP_RETREAT, CP_FLEE,	CP_AVOID };
	for ( int bit : order ) {
		if ( flags & bit ) {
			flags &= ~bit;
			if ( bit == CP_CLOSEST ) {
				flags |= CP_APPROACH_ENEMY;
			} else if ( bit == CP_COVER ) {
				flags |= CP_DUCK;
			} else if ( bit == CP_FLEE ) {
				flags |= CP_COVER | CP_AVOID_ENEMY;
			}
			return flags;
		}
	}
	return CP_ANY;
}
}
