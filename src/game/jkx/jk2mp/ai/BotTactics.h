// Copyright (C) 2026 JKX
#pragma once
#include "../../mp/Charge.h"
#include "../../mp/ForcePowers.h"
#include "../../mp/RocketLock.h"

// Raven ai_main.c. Weapon numbers here are JKX inventory slots.
namespace jkx {
// Revenge is keyed by client slot, unlike the current enemy's spawn ID.
constexpr void ForgetRevenge( int clientNum, int &revengeEnemy, int &revengeHateLevel ) {
	if ( revengeEnemy == clientNum ) {
		revengeEnemy	 = -1;
		revengeHateLevel = 0;
	}
}

// GetIdealDestination preserves the chosen destination during the
// chickenWussCalculationTime hold, unless close separation takes priority.
constexpr bool RetreatToItem( bool previous, bool holding, bool retreat, float distance, int distChange ) {
	if ( distance < distChange ) {
		return false;
	}
	return holding ? previous : retreat && distance > 400;
}

constexpr int WPFLAG_JUMP			  = 0x10;
constexpr int WPFLAG_DUCK			  = 0x20;
constexpr int WPFLAG_SNIPEORCAMPSTAND = 0x800;
constexpr int WPFLAG_SNIPEORCAMP	  = 0x2000;

enum class campPose_t {
	none,
	stand,
	crouch
};

constexpr bool CanCampWithWeapon( int weapon ) {
	// Saber and baton in both games, plus Academy's unarmed melee slot.
	return weapon >= 0 && weapon != 2 && weapon != 12 && weapon != 15;
}

constexpr campPose_t CampPose( int flags, int camper, bool enabled, bool retreat, int weapon, int previous ) {
	// Raven checks the previous point's nonzero index, even on a valid trail.
	if ( !enabled || !camper || ( camper != 2 && !retreat ) || !CanCampWithWeapon( weapon ) || previous <= 0 ) {
		return campPose_t::none;
	}
	if ( flags & WPFLAG_SNIPEORCAMPSTAND ) {
		return campPose_t::stand;
	}
	return flags & WPFLAG_SNIPEORCAMP ? campPose_t::crouch : campPose_t::none;
}

constexpr int CampDeadline( int now, int draw ) {
	return now + 30000 + draw;
}

constexpr bool ContinueCamping( int now, int until, bool visible, bool touching, int weapon ) {
	// StandardBotAI checks time and sight every frame. Only WPTouchRoutine
	// checks the melee exclusion. bot_camp itself controls entry only.
	return !visible && until >= now && ( !touching || until == now || CanCampWithWeapon( weapon ) );
}

// StandardBotAI requires a surplus even though casting accepts exact cost.
constexpr bool BotMayHeal( bool academy, int health, int rank, int energy, bool enemy, bool camping ) {
	const int cost = ForceHealCost( academy, rank );
	return health < 50 && cost && energy > cost && ( rank > 1 || ( rank == 1 && !enemy && camping ) );
}

constexpr int WPFLAG_NOVIS		 = 0x400;
constexpr int WPFLAG_WAITFORFUNC = 0x1000;
constexpr int WPFLAG_NOMOVEFUNC	 = 0x200000;

enum class waypointSight_t {
	clear,
	blocked,
	shield
};

enum class routeStatus_t {
	travel,
	lostSight,
	timeout,
	shield,
	unreachable
};

constexpr routeStatus_t WaypointStatus( int now, int seenTime, int travelTime, bool hostileShield ) {
	if ( travelTime < now ) {
		return routeStatus_t::timeout;
	}
	if ( seenTime < now ) {
		return routeStatus_t::lostSight;
	}
	return hostileShield ? routeStatus_t::shield : routeStatus_t::travel;
}

constexpr int WaypointSeenTime( int now, int previous, int flags, bool visible ) {
	return visible || ( flags & WPFLAG_NOVIS ) ? now + 1500 : previous;
}

// CheckForFunc traces 64 units down. Opposite stop bands must not overlap.
constexpr bool WaypointOverStop( float waypoint, float surface ) {
	return waypoint >= surface && waypoint - surface < 64;
}

constexpr bool WaitingForNow( float horizontal, float distance, bool riding ) {
	return horizontal < 16.0f && distance > 100.0f && riding;
}

constexpr bool WaitForFunc( int flags, bool present ) {
	return ( !present && ( flags & WPFLAG_WAITFORFUNC ) ) || ( present && ( flags & WPFLAG_NOMOVEFUNC ) );
}

constexpr int WPFLAG_ONEWAY_FWD	 = 0x4000;
constexpr int WPFLAG_ONEWAY_BACK = 0x8000;

// Raven's compiled FJSR policy marks these links unavailable even at rank three.
constexpr int FORCE_JUMP_DISABLED = 999;

constexpr int JumpRequirement( int flags, float previousRise, float nextRise ) {
	if ( ( flags & WPFLAG_JUMP ) && ( previousRise > 128 || nextRise > 128 ) ) {
		return FORCE_JUMP_DISABLED;
	}
	return 0;
}

constexpr bool PassWayCheck( bool backwards, int flags, float rise, int requiredRank, int rank ) {
	if ( flags & ( backwards ? WPFLAG_ONEWAY_FWD : WPFLAG_ONEWAY_BACK ) ) {
		return false;
	}
	return rise <= 64.0f || rank >= requiredRank;
}

constexpr int NextWaypoint( int current, int count, bool backwards ) {
	const int next = current + ( backwards ? -1 : 1 );
	return next >= 0 && next < count ? next : -1;
}
// ai_main.c WPTouchRoutine and StandardBotAI. A shortcut is only a leg.
constexpr bool BotTouchesDestination( float distance ) {
	return distance < 32.0f;
}

constexpr bool BotMayGrabDestination( int destinationGrabTime, int now ) {
	return destinationGrabTime < now;
}

constexpr bool DangerInRange( float distance, float bestDist, bool fullRange ) {
	return distance < bestDist * ( fullRange ? 1.0f : 0.5f );
}

constexpr bool MayScanDanger( int now, int escapeDirTime ) {
	return now - escapeDirTime > 4000;
}

constexpr int BotDestinationDeadline( int now, bool trailBlocked, bool escaping = false ) {
	return now + ( trailBlocked ? 10000 : escaping ? 500 : 3500 );
}

constexpr float BotWeaponCanLead( int weapon ) {
	switch ( weapon ) {
		case 0:
		case 4:
		case 9:
			return 0.5f;
		case 1:
		case 6:
			return 0.35f;
		case 5:
			return 0.45f;
		case 8:
			return 0.7f;
		default:
			return 0;
	}
}
enum class botFire_t {
	primary,
	secondary,
	release
};

constexpr botFire_t ShouldSecondaryFire( int weapon, float distance, int ammo, int held, int altChargeTime,
										 int lockMsec, bool academy = false ) {
	const int cost = ShotCost( ArenaWeapon( weapon, academy ), true, academy );
	if ( ammo < cost ) {
		return botFire_t::primary;
	}
	if ( held >= 0 && weapon == 8 ) {
		// The bot counts ten 75 ms ticks even in Academy Siege. It gives
		// up after five seconds, or switches to primary at close range.
		if ( held > 5000 || lockMsec >= rocketLock_t::guidance ) {
			return botFire_t::release;
		}
		return distance > 250 ? botFire_t::secondary : botFire_t::primary;
	}
	if ( held >= 0 && ( weapon == 0 || weapon == 6 || ( academy && weapon == 13 ) ) ) {
		return held > altChargeTime ? botFire_t::release : botFire_t::secondary;
	}
	if ( ( ( weapon == 0 || weapon == 1 ) && distance < 300 ) || ( weapon == 4 && distance > 300 ) ||
		 ( weapon == 5 && distance > 250 && distance < 600 ) || ( weapon == 8 && distance > 250 ) ) {
		return botFire_t::secondary;
	}
	return botFire_t::primary;
}

constexpr bool BotIsAChickenWuss( int health, int weapon, bool specialist, bool enemySaber, float distance ) {
	return health < 40 || weapon == 12 || ( weapon == 2 && !specialist ) || weapon == 0 ||
		   ( weapon != 2 && enemySaber && distance < 512 );
}
}
