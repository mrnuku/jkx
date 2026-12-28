// Copyright (C) 2026 JKX
#ifndef __GAME_JK2_COMBAT_POLICY_H__
#define __GAME_JK2_COMBAT_POLICY_H__

#include "WeaponIdentity.h"

namespace jk2 {

// G_MissileImpact gives higher defense a second roll when the first misses.
template<class Random> inline bool ReflectSaberBolt( Random &random, int defense ) {
	return ( defense > 1 && random( 4 ) != 0 ) || ( defense > 0 && random( 2 ) != 0 );
}

// G_ReflectMissile tests defense before drawing for a preferred opponent.
template<class Random> inline bool AimReflectedBolt( Random &random, int defense ) {
	return defense > 2 || ( defense == 2 && random( 4 ) == 0 );
}

// Outcast wp_saber.cpp: ForceGrip and the FP_GRIP branch of WP_ForcePowerRun.
inline constexpr int GRIP_MIN_ENERGY = 26;

inline int GripFirstDelay( int rank ) {
	return rank == 1 ? 250 : 1000;
}

inline int GripDamage( int rank ) {
	return rank >= 3 ? 9 : ( rank == 2 ? 6 : 0 );
}

inline float GripCarrySpeed( float distance ) {
	const float third = distance / 3.0f;
	const float scale = third < 5.0f ? 5.0f : third;
	return scale * scale;
}

template<class Random> inline int GripTickDelay( Random &random, int rank, bool playerTarget ) {
	if ( playerTarget ) {
		return 100 + random.RandomInt( 501 );
	}
	return rank >= 3 ? 150 + random.RandomInt( 601 ) : 250 + random.RandomInt( 751 );
}

} // namespace jk2

namespace jk2 {
// G_MissileImpact gates reflection before drawing either defense roll.
inline bool CanReflectMissile( jkx::weapon_t weapon, int skill ) {
	switch ( weapon ) {
		case jkx::weapon_t::WP_FLECHETTE:
		case jkx::weapon_t::WP_DEMP2:
			return skill <= 0;
		case jkx::weapon_t::WP_BOWCASTER:
		case jkx::weapon_t::WP_REPEATER:
			return skill < 2;
		default:
			return true;
	}
}

// Outcast NPC_combat.cpp: ChangeWeapon sets burstSpacing, and ShootThink
// exposes that deadline to observers independently of the next shot time.
inline int RangedAttackDebounce( jkx::weapon_t weapon, bool alternate, int skill ) {
	const int difficulty = skill < 0 ? 0 : skill > 2 ? 2 : skill;
	switch ( weapon ) {
		case jkx::weapon_t::WP_BLASTER:
			return alternate ? 1500 - 500 * difficulty : 1000 - 250 * difficulty;
		case jkx::weapon_t::WP_BOT_LASER:
			return 2000 - 500 * difficulty;
		case jkx::weapon_t::WP_BRYAR_PISTOL:
			return 1000;
		case jkx::weapon_t::WP_BOWCASTER:
			return 1000 - 250 * difficulty;
		case jkx::weapon_t::WP_DISRUPTOR:
			return alternate ? 2500 - 500 * difficulty : 1000;
		case jkx::weapon_t::WP_REPEATER:
			return alternate ? 2000 : 1500 - 500 * difficulty;
		case jkx::weapon_t::WP_DEMP2:
			return 1000;
		case jkx::weapon_t::WP_FLECHETTE:
			return alternate ? 2000 : 1000;
		case jkx::weapon_t::WP_ROCKET_LAUNCHER:
			return 2500 - 500 * difficulty;
		default:
			return 0;
	}
}

} // namespace jk2

namespace jkx {
constexpr float ConcussionPushJK3MP( float distance ) {
	return distance < 350.0f ? 500.0f - distance : 150.0f;
}

struct shieldDamage_t {
	int healthDamage;
	int shieldSpent;
};

} // namespace jkx

namespace jk2 {
enum jediRank_t {
	RANK_CIVILIAN,
	RANK_CREWMAN,
	RANK_ENSIGN,
	RANK_LT_JG,
	RANK_LT,
	RANK_LT_COMM,
	RANK_COMMANDER,
	RANK_CAPTAIN
};

inline bool JediCanDodge( jediRank_t rank ) {
	return rank == RANK_CREWMAN || rank >= RANK_LT_JG;
}

// WP_RunSaber selects linear speed from the distance to this frame's steering destination.
inline float SaberFlightSpeed( int rank, bool returning, float distance, bool hasTarget, float targetMaxX ) {
	if ( returning ) {
		return 500.0f;
	}
	if ( rank == 3 && !hasTarget ) {
		return distance < 200.0f ? 400.0f - 2.0f * distance : 500.0f;
	}
	if ( distance < 50.0f ) {
		const float speed = 2.0f * distance + 30.0f;
		if ( speed < 120.0f && distance > ( hasTarget ? targetMaxX : 24.0f ) ) {
			return 120.0f;
		}
		return speed;
	}
	return 500.0f;
}

// Outcast Jedi_CombatDistance tests the commanded throw distance before ordinary aggression.
inline int JediThrowDirection( int enemyDistance, float throwDistance ) {
	if ( enemyDistance < throwDistance ) {
		return -1;
	}
	if ( enemyDistance > throwDistance && enemyDistance > 100 ) {
		return 1;
	}
	return 0;
}

inline int JediDirection( float gap, int aggression, bool lockedEnemy, bool dontFire, bool grounded, bool canAdvance ) {
	if ( lockedEnemy ) {
		return gap < 64.0f ? -1 : 0;
	}
	if ( ( dontFire && gap <= 64.0f ) || gap <= -16.0f || ( gap <= 50.0f && aggression < 4 ) ) {
		return -1;
	}
	if ( gap > 256.0f ) {
		return aggression > 0 ? 1 : 0;
	}
	return gap > 0.0f && aggression > 5 && grounded && canAdvance && ( gap > 200.0f || !dontFire ) ? 1 : 0;
}

} // namespace jk2

namespace jkx {
// Ordinary player shield behavior from Raven's g_combat.cpp CheckArmor.
inline shieldDamage_t SplitShieldDamage( int damage, int shield, int maxHealth ) {
	if ( damage <= 0 || shield <= 0 ) {
		return { damage, 0 };
	}
	if ( damage == 1 ) {
		return { 1, 1 };
	}

	// ARMOR_PROTECTION is 40 percent. Round up without overflowing an int.
	const int absorbed = shield > maxHealth / 2 ? damage : damage / 5 * 2 + ( damage % 5 * 2 + 4 ) / 5;
	const int spent	   = absorbed < shield ? absorbed : shield;
	return { damage - spent, spent };
}

} // namespace jkx

#endif
