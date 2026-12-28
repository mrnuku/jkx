// Copyright (C) 2026 JKX
#pragma once

#include "../../force/Rage.h"
#include "../../mp/Enhancement.h"
#include "../../mp/SaberLoadout.h"
#include "../../weapon/WeaponIdentity.h"

namespace jkx {

// NPC_BSST_Default and NPC_BSGrenadier_Default request a scripted shot
// before patrol or combat. NPC_ExecuteBState can still clear the buttons
// for a protected enemy, after ShootThink spent the burst interval.
enum class infantryRequest_t {
	None,
	Suppressed,
	Attack
};

constexpr infantryRequest_t InfantryRequestJK3MP( bool forced, bool dontFire, int now, int shotTime,
												  bool protectedEnemy ) {
	if ( ( !forced && dontFire ) || now < shotTime ) {
		return infantryRequest_t::None;
	}
	return protectedEnemy ? infantryRequest_t::Suppressed : infantryRequest_t::Attack;
}

// Weapons carried by the arena infantry profiles after NPC_Begin.
// The arena treats the Academy Bryar slot as WP_BLASTER_PISTOL.
constexpr bool InfantryWeaponJK3MP( weapon_t weapon ) {
	return weapon == weapon_t::WP_BLASTER || weapon == weapon_t::WP_BLASTER_PISTOL ||
		   weapon == weapon_t::WP_BRYAR_PISTOL || weapon == weapon_t::WP_REPEATER || weapon == weapon_t::WP_FLECHETTE ||
		   weapon == weapon_t::WP_ROCKET_LAUNCHER || weapon == weapon_t::WP_MELEE || weapon == weapon_t::WP_DISRUPTOR;
}

// NPC_BSST_Attack counts the firer as an ally inside the blast radius.
constexpr bool InfantryRocketUnsafeJK3MP( weapon_t weapon, float distanceSq ) {
	return weapon == weapon_t::WP_ROCKET_LAUNCHER && distanceSq < 128 * 128;
}

constexpr bool InfantryGuideJK3MP( weapon_t weapon, bool moving, int skill ) {
	return weapon == weapon_t::WP_ROCKET_LAUNCHER && !moving && skill > 1;
}

// ST_Attack and Boba_FireDecide replace ATTACK with ALT and pre-load
// weaponTime. PM_Weapon returns before PM_DoChargedWeapons and the next
// NPC pmove drops the tap. This attempt cannot launch an unlocked rocket.
constexpr int GuidedAttemptDelayJK3MP( bool fett, int roll ) {
	return ( fett ? 500 : 1000 ) + roll;
}

// PM_Weapon scales only the interval added by the discharge. Charge
// attempts, AI burst spacing and the grenade windup are separate timers.
constexpr int InfantryWeaponUntilJK3MP( int now, int interval, const enhancementMP_t &powers ) {
	const bool active = powers.rageUntil > 0 && powers.rageUntil >= now;
	return now + RageFireTime( interval, active, powers.rageRecovery > now );
}

// PM_Weapon selects the zoomed disruptor pose before WeaponAttackAnim.
// The arena's alternate disruptor hitscan is the scoped shot. Other
// long guns, including Fett's launcher, keep the same attack on ALT.
constexpr const char *InfantryAttackClipJK3MP( weapon_t weapon, bool alternate ) {
	if ( weapon == weapon_t::WP_DISRUPTOR && alternate ) {
		return "BOTH_ATTACK4";
	}
	if ( weapon == weapon_t::WP_THERMAL ) {
		return "BOTH_THERMAL_THROW";
	}
	return weapon == weapon_t::WP_BLASTER_PISTOL || weapon == weapon_t::WP_BRYAR_PISTOL ? "BOTH_ATTACK2"
																						: "BOTH_ATTACK3";
}

constexpr int RocketRecoveryJK3MP( bool fett, bool clear, int roll ) {
	return clear ? ( fett ? 500 : 3000 ) + roll : 0;
}

// ST_CheckFireState lets a runner take a clear shot, never a speculative one.
constexpr bool InfantryRunnerJK3MP( bool scout, bool retreat, bool transition ) {
	return scout || retreat || transition;
}

constexpr bool InfantryFaceEnemyJK3MP( bool visible, bool inPVS, bool scout, bool retreat, bool fleeing ) {
	return !retreat && !fleeing && ( visible || ( inPVS && !scout ) );
}

constexpr int InfantryDuckUntilJK3MP( int roam, int stick ) {
	return roam > stick ? roam : stick;
}

// NPC_CheckEnemyStealth requires saberHolstered == 0. A player with one
// blade of a pair lit still has an active saber, but misses this bonus.
constexpr bool InfantryBladeJK3MP( bool activeEquipped, bool flying, int holstered, int sabers, int firstMask,
								   int secondMask ) {
	if ( !activeEquipped || flying || holstered ) {
		return false;
	}
	const int style = SaberPairStyleJK3MP( sabers & 15, ( sabers >> 4 ) & 15 );
	return style == 7 ? ( firstMask & 2 ) != 0 : style != 6 || secondMask != 0;
}

constexpr bool InfantryCloseJK3MP( bool crouched, bool saber, float distanceSq ) {
	return !crouched && distanceSq < ( saber ? 100 * 100 : 40 * 40 );
}

constexpr float InfantryRangeJK3MP( float range ) {
	return range > 1024 ? range : 1024;
}

constexpr bool InfantryVisibleJK3MP( float distanceSq, float range ) {
	const float maximum = InfantryRangeJK3MP( range );
	return distanceSq <= maximum * maximum;
}

// After LOS, walkers and targets inside DISTANCE_THRESHOLD are acquired
// before the ordinary sight timestamp is written. Patrol already requires
// LOOK_FOR_ENEMIES and codemp fixes light at full and turning_rating at 5.
// Even crouched, the turning term alone (5*.25*.9) beats both thresholds.
constexpr bool InfantryRecordSightJK3MP( bool close, bool walker, float distanceSq, float range ) {
	const float threshold = InfantryRangeJK3MP( range ) * 0.075f;
	return close || ( !walker && distanceSq >= threshold * threshold );
}

constexpr bool InfantryAlternateJK3MP( weapon_t weapon, bool alternate, float distanceSq ) {
	// Raven clears the explosive alternate permanently when too close.
	return alternate &&
		   ( distanceSq >= 128 * 128 || ( weapon != weapon_t::WP_FLECHETTE && weapon != weapon_t::WP_REPEATER ) );
}

// NPC_ApplyWeaponFireDelay skips the wind-up for a shot inside
// attackDebounceTime. A request at the deadline starts a new wind-up.
constexpr int GrenadierWindupJK3MP( bool thermal, int now, int debounce ) {
	return now < debounce ? 0 : thermal ? 700 : 300;
}

struct infantryBurstMP_t {
	int minimum;
	int maximum;
	int spacing;
};

// ShootThink counts the initial shot separately from the additional
// shots it draws. The last of those starts the full burst pause.
constexpr int InfantryBurstLeftJK3MP( infantryBurstMP_t burst, int count, int roll ) {
	return !burst.maximum ? 0 : count ? count - 1 : burst.minimum + roll;
}

constexpr infantryBurstMP_t InfantryBurstJK3MP( weapon_t weapon, bool alternate, int skill ) {
	switch ( weapon ) {
		case weapon_t::WP_SABER:
			return { 0, 0, 0 };
		case weapon_t::WP_BOWCASTER:
			return { 0, 0, skill == 0 ? 1000 : skill == 1 ? 750 : 500 };
		case weapon_t::WP_DISRUPTOR:
			return { 0, 0, alternate ? 2500 - skill * 500 : 1000 };
		case weapon_t::WP_THERMAL:
			return { 0, 0, 3000 - skill * 500 };
		case weapon_t::WP_STUN_BATON:
			return { 0, 0, 1000 };
		case weapon_t::WP_MELEE:
			// NPC_ChangeWeapon leaves the initial burstSpacing at zero.
			return { 0, 0, 0 };
		case weapon_t::WP_REPEATER:
			return alternate ? infantryBurstMP_t{ 0, 0, 2000 } : infantryBurstMP_t{ 3, 10, 1500 - skill * 500 };
		case weapon_t::WP_BLASTER:
			return alternate ? infantryBurstMP_t{ 3, 3, 1500 - skill * 500 }
							 : infantryBurstMP_t{ 0, 0, 1000 - skill * 250 };
		case weapon_t::WP_FLECHETTE:
			return { 0, 0, alternate ? 2000 : 1000 };
		case weapon_t::WP_ROCKET_LAUNCHER:
			return { 0, 0, skill == 0 ? 2500 : skill == 1 ? 2000 : 1500 };
		default:
			return { 0, 0, 1000 };
	}
}

// ShootThink uses shotTime to pace a burst. NPC_AttackDebounceForWeapon
// keeps the weapon raised for the full pause even on intermediate shots.
struct arenaShotTiming_t {
	int count;
	int shotTime;
	int attackDebounceTime;
};

constexpr arenaShotTiming_t ArenaShotTimingJK3MP( infantryBurstMP_t burst, int remaining, int roll, int now ) {
	const int count = InfantryBurstLeftJK3MP( burst, remaining, roll );
	return { count, count ? now : now + burst.spacing, now + burst.spacing };
}

constexpr int EmplacedShotTimeJK3MP( arenaShotTiming_t timing, infantryBurstMP_t burst, int now, int skill ) {
	return burst.maximum && timing.shotTime == now ? now + ( skill == 0	  ? 350
															 : skill == 1 ? 300
																		  : 200 )
												   : timing.shotTime;
}

constexpr float InfantryChestJK3MP( float maximum, bool walker ) {
	return walker ? 0.0f : maximum * 0.2f;
}

constexpr float InfantryLaneJK3MP( weapon_t weapon ) {
	return weapon == weapon_t::WP_BLASTER ? 2.0f : 0.0f;
}

constexpr int AdjustAimJK3MP( int previous, int change, int aim ) {
	const int next = previous + change;
	return next > aim ? aim : next < -30 ? -30 : next;
}

constexpr bool DuelFireJK3MP( bool fighting, weapon_t target, weapon_t opponent ) {
	return fighting && target == weapon_t::WP_SABER && opponent == weapon_t::WP_SABER;
}

// NPC_BSEmplaced issues SCF_FIRE_WEAPON before the line and duel checks.
// The final NPC_ExecuteBState protection veto still applies to that command.
constexpr bool EmplacedAttackJK3MP( bool hurt, bool forced, bool clear, bool dontFire, bool duel,
									bool protectedTarget ) {
	return !hurt && !protectedTarget && ( forced || ( clear && !dontFire && !duel ) );
}

constexpr bool SearchFiresJK3MP( bool temporary, bool invalidWaypoint ) {
	return invalidWaypoint || !temporary;
}

constexpr float TrackScaleJK3MP( float tolerance, float error, bool retry, float roll ) {
	if ( tolerance <= 0 || ( retry && error > roll * tolerance ) ) {
		return 0;
	}
	return ( retry ? 0.375f : 0.5f ) * ( tolerance - error + 1 ) / tolerance;
}

constexpr bool InfantryClearJK3MP( bool enemy, bool hostile, bool damageable, bool glass, int health ) {
	return enemy || hostile || ( damageable && ( glass || health < 40 ) );
}

constexpr bool InfantryScoutJK3MP( bool chase, bool scripted, bool clear, int sinceClear ) {
	return chase && !scripted && !clear && sinceClear > 5000;
}

constexpr bool InfantryGrenadeJK3MP( weapon_t weapon, bool alternate ) {
	// Both shots of the alternate volley are grenades. Neither uses the
	// straight first pellet or the remaining primary pellets' scatter.
	return weapon == weapon_t::WP_FLECHETTE && alternate;
}

constexpr float InfantrySpreadJK3MP( weapon_t weapon, int index, float spread ) {
	// WP_FlechetteMainFire always sends the first pellet down the crosshair.
	return weapon == weapon_t::WP_FLECHETTE ? ( index == 0 ? 0.0f : 4.0f ) : spread;
}

} // namespace jkx
