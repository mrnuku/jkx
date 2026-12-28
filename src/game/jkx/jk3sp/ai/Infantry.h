// Copyright (C) 2026 JKX
#pragma once
#include <string.h>
#include "../../weapon/WeaponIdentity.h"

namespace jkx {
// Raven, NPC_combat.cpp (ChangeWeapon and NPC_AttackDebounceForWeapon).
// A cinematic shot uses burst spacing, independent of the attack clip length.
constexpr int CinematicBurstSpacing( weapon_t weapon, bool altFire, int skill ) {
	switch ( weapon ) {
		case weapon_t::WP_BOT_LASER:
			return 600 - skill * 200;
		case weapon_t::WP_BLASTER:
			if ( altFire ) {
				return 1500 - skill * 500;
			}
			[[fallthrough]];
		case weapon_t::WP_BLASTER_PISTOL:
		case weapon_t::WP_BOWCASTER:
			return 1000 - skill * 250;
		case weapon_t::WP_DISRUPTOR:
		case weapon_t::WP_TUSKEN_RIFLE:
			return altFire ? 2500 - skill * 500 : 1000;
		case weapon_t::WP_REPEATER:
			return altFire ? 2000 : 1500 - skill * 500;
		case weapon_t::WP_FLECHETTE:
			return altFire ? 2000 : 1000;
		case weapon_t::WP_ROCKET_LAUNCHER:
			return 2500 - skill * 500;
		case weapon_t::WP_THERMAL:
			return skill == 0 ? 4500 : skill == 1 ? 3000 : 2000;
		case weapon_t::WP_CONCUSSION:
			return altFire || skill == 2 ? 1200 : skill == 1 ? 1800 : 2300;
		case weapon_t::WP_NOGHRI_STICK:
			return 2250 - skill * 750;
		case weapon_t::WP_BRYAR_PISTOL:
		case weapon_t::WP_DEMP2:
			return 1000;
		default:
			return 0;
	}
}

// Academy NPC_RunBehavior handles the Tusken and Noghri weapons before troop groups.
enum class infantryAttack_t {
	Chase,
	Strike,
	Alternate,
	Sniper
};

constexpr bool TuskenPatrolJK3( weapon_t weapon, bool altFire ) {
	return weapon == weapon_t::WP_TUSKEN_STAFF || ( weapon == weapon_t::WP_TUSKEN_RIFLE && !altFire );
}

constexpr bool TuskenTauntDueJK3( int unseen, float distance, float boundsMin, int now, int next ) {
	return unseen < 3000 && distance >= boundsMin + 65.0f && now >= next;
}

constexpr infantryAttack_t TuskenAttack( bool rifle, bool altFire, float enemyDist, float boundsMin, int unseenTime ) {
	if ( rifle && altFire ) {
		return infantryAttack_t::Sniper;
	}
	if ( enemyDist >= boundsMin + 65.0f && ( !rifle || unseenTime >= 3000 ) ) {
		return infantryAttack_t::Chase;
	}
	return enemyDist > boundsMin + 40.0f ? infantryAttack_t::Alternate : infantryAttack_t::Strike;
}

// NPC_RunBehavior and AI_Sniper / AI_Grenadier use squared world distances.
enum class infantryOrder_t {
	Ordinary,
	Aim,
	Close,
	Scope,
	Punch,
	Throw,
	Pursue,
	Hold
};

constexpr infantryOrder_t RangedOrderJK3( weapon_t weapon, bool altFire, float distanceSquared, bool clearPath,
										  bool activeSaber, bool hasThermal, bool hasMelee, bool clearShot,
										  float horizontalSquared ) {
	if ( weapon == weapon_t::WP_DISRUPTOR || ( weapon == weapon_t::WP_TUSKEN_RIFLE && altFire ) ) {
		if ( altFire && distanceSquared < 128 * 128 && clearPath ) {
			return infantryOrder_t::Close;
		}
		if ( !altFire && distanceSquared > 256 * 256 ) {
			return infantryOrder_t::Scope;
		}
		return altFire ? infantryOrder_t::Aim : infantryOrder_t::Ordinary;
	}
	if ( weapon == weapon_t::WP_THERMAL ) {
		if ( !activeSaber && hasMelee && distanceSquared < 128 * 128 && clearPath ) {
			return infantryOrder_t::Punch;
		}
		return clearShot && horizontalSquared < 1024 * 1024 ? infantryOrder_t::Hold : infantryOrder_t::Pursue;
	}
	if ( weapon == weapon_t::WP_MELEE ) {
		if ( hasThermal && ( activeSaber || distanceSquared > 256 * 256 ) ) {
			return infantryOrder_t::Throw;
		}
		return clearShot && distanceSquared <= 64 * 64 ? infantryOrder_t::Hold : infantryOrder_t::Pursue;
	}
	return infantryOrder_t::Ordinary;
}

// NPC_IsTrooper follows the dedicated Tusken and Noghri dispatch.
constexpr bool TroopEligible( weapon_t weapon, bool noGroups ) {
	return noGroups && weapon != weapon_t::WP_NONE && weapon != weapon_t::WP_SABER &&
		   weapon != weapon_t::WP_TUSKEN_RIFLE && weapon != weapon_t::WP_TUSKEN_STAFF &&
		   weapon != weapon_t::WP_NOGHRI_STICK;
}

constexpr int HazardStumble( int rank, bool pull, bool front ) {
	return rank < 3 ? 0 : ( pull == front ? 80 : -40 );
}

constexpr bool TrooperSmackAway( bool kneeling, float muzzleDistance, float alignment, bool clear ) {
	return !kneeling && muzzleDistance < 40 && ( alignment <= 0.95f || !clear );
}

constexpr bool TroopCanFire( bool atPosition, int timeSinceSeen ) {
	return atPosition && timeSinceSeen < 1500;
}

constexpr bool TroopCanKneel( float speed, bool kneeling, int now, int kneelTime ) {
	return speed < 1.0f && !kneeling && now > kneelTime;
}

// NPC_FindCombatPointRetry drops flank, approach and cover in this order.
// Clear sight, safe approach and an unoccupied destination remain mandatory.
constexpr int TroopPointPass( bool flank, bool approach, bool cover ) {
	return !cover ? 3 : !approach ? 2 : !flank ? 1 : 0;
}

constexpr int TroopRow( int index ) {
	return ( index + 1 ) / 2;
}

constexpr int TroopSide( int index, bool hazard ) {
	return index == 0 ? 0 : ( index % 2 ? 1 : -1 ) * ( hazard ? 50 : 20 );
}

// PM_JetPackAnim picks a direction only once. Even a Force landing
// already playing on the legs protects that selection from replacement.
inline bool ForceJumpingAnim( const char *clip ) {
	return !strcmp( clip, "BOTH_FORCEJUMP1" ) || !strcmp( clip, "BOTH_FORCEINAIR1" ) ||
		   !strcmp( clip, "BOTH_FORCELAND1" ) || !strcmp( clip, "BOTH_FORCEJUMPBACK1" ) ||
		   !strcmp( clip, "BOTH_FORCEINAIRBACK1" ) || !strcmp( clip, "BOTH_FORCELANDBACK1" ) ||
		   !strcmp( clip, "BOTH_FORCEJUMPLEFT1" ) || !strcmp( clip, "BOTH_FORCEINAIRLEFT1" ) ||
		   !strcmp( clip, "BOTH_FORCELANDLEFT1" ) || !strcmp( clip, "BOTH_FORCEJUMPRIGHT1" ) ||
		   !strcmp( clip, "BOTH_FORCEINAIRRIGHT1" ) || !strcmp( clip, "BOTH_FORCELANDRIGHT1" );
}

inline const char *JetPackAnim( float dotF, float dotR ) {
	if ( ( dotR < 0 ? -dotR : dotR ) > ( dotF < 0 ? -dotF : dotF ) * 1.5 ) {
		if ( dotR > 150 ) {
			return "BOTH_FORCEJUMPRIGHT1";
		}
		if ( dotR < -150 ) {
			return "BOTH_FORCEJUMPLEFT1";
		}
	} else if ( dotF < -150 ) {
		return "BOTH_FORCEJUMPBACK1";
	}
	return "BOTH_FORCEJUMP1";
}

constexpr float RocketHeightLimit( float horizontal ) {
	return horizontal < 512 ? 200 * horizontal / 512 : 200;
}

constexpr float RocketMaintainHeight( float diff, float horizontal, float speed ) {
	if ( diff > RocketHeightLimit( horizontal ) ) {
		if ( speed <= 0 ) {
			return speed - 4;
		}
		return speed * 0.7f < 2 ? 0 : speed * 0.7f;
	}
	if ( diff < -200 && speed < 0 ) {
		return 0;
	}
	return speed;
}

// RT_Flying_Hunt counts decisions. Roll only when starting a delay.
constexpr int RocketBackoffDelay( int health, bool backing, int delay, int roll ) {
	return health <= 50 || backing ? 0 : ( delay > 0 ? delay - 1 : roll );
}

constexpr bool JetJumpRange( bool rocket, float span, float height ) {
	return span >= 0 && span <= ( rocket ? 1200 : 750 ) && height >= ( rocket ? -1000 : -450 ) &&
		   ( !rocket || span >= 256 || height <= -32 || height >= 32 );
}
enum class bobaResponse_t {
	Fall,
	Flip,
	Roll,
	Resist
};

constexpr bobaResponse_t BobaResponse( bool force, int evade, int choice ) {
	if ( evade ) {
		return choice ? bobaResponse_t::Roll : bobaResponse_t::Flip;
	}
	return force && !choice ? bobaResponse_t::Resist : bobaResponse_t::Fall;
}

constexpr bool BobaFullResistJK3( bool grounded, bool crouch, bool down, bool special ) {
	return grounded && !crouch && !down && !special;
}

constexpr int BobaDirection( float forward, float right ) {
	return forward >= 0.4f ? 0 : forward <= -0.4f ? 1 : right > 0 ? 3 : 2;
}

constexpr int BOBA_FLAME_MS = 3000;

constexpr bool BobaAlternateCommandJK3( weapon_t weapon, bool alternate ) {
	return alternate && ( weapon == weapon_t::WP_BLASTER || weapon == weapon_t::WP_DISRUPTOR ||
						  weapon == weapon_t::WP_ROCKET_LAUNCHER );
}

constexpr bool BobaFireReady( weapon_t weapon, float distance, int unseen ) {
	return unseen < 1000 && ( weapon == weapon_t::WP_BLASTER || weapon == weapon_t::WP_DISRUPTOR ||
							  ( weapon == weapon_t::WP_ROCKET_LAUNCHER && distance > 400 ) );
}

constexpr bool BobaBlockedJump( bool sniper, bool flying, int blockedMs ) {
	return !flying && blockedMs > ( sniper ? 3000 : 1000 );
}

constexpr bool BobaSniperReady( float range, int unseen ) {
	return range < 50 && unseen < 1000;
}

constexpr bool BobaRocketRange( float distance ) {
	return distance > 300 && distance < 2000;
}

// NPC_CollectCombatPoints expands the radius with CP_TRYFAR, then sorts nearest first.
constexpr bool BobaBetterPoint( float distanceSquared, bool predicted, float bestSquared, bool bestPredicted ) {
	return distanceSquared < 2048 * 2048 && ( predicted != bestPredicted ? predicted : distanceSquared < bestSquared );
}
constexpr int BobaFleeBonus( int count ) {
	return count < 6 ? ( 6 - count ) * 1000 : 0;
}

constexpr bool RocketHoming( bool primary, int draw ) {
	return primary && draw == 0;
}
constexpr bool RocketShotSafe( weapon_t weapon, bool alt, float distanceSqr ) {
	return distanceSqr >= 128 * 128 ||
		   ( weapon != weapon_t::WP_ROCKET_LAUNCHER && ( weapon != weapon_t::WP_CONCUSSION || alt ) &&
			 ( weapon != weapon_t::WP_FLECHETTE || !alt ) );
}

constexpr bool SniperMiss( int aim, int count, float distanceSquared ) {
	return distanceSquared > 256 * 256 && count < 5 - aim;
}
constexpr int SniperLagSteps( int aim, int skill ) {
	const int steps = 8 - ( aim + skill ) * 3;
	return steps > 0 ? steps : 0;
}

constexpr bool NoghriMelee( float enemyDistSquared ) {
	return enemyDistSquared < 48 * 48;
}
}
