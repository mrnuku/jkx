// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"
#include "../weapon/WeaponIdentity.h"
#include "../jk3sp/weapon/Combat.h"

namespace jkx {
constexpr bool ArenaShooter( gameVariant_t variant, bool mapShooter, bool weaponShooter ) {
	return ( variant == gameVariant_t::JK2MP && mapShooter ) ||
		   ( variant == gameVariant_t::JK3MP && ( mapShooter || weaponShooter ) );
}

// Academy WPTable accepts these names. FireWeapon returns without
// a shot, but misc_weapon_shooter_fire still schedules its next think.
constexpr bool SilentShooterJK3SP( gameVariant_t variant, const char *name ) {
	if ( variant != gameVariant_t::JK3SP || !name ) {
		return false;
	}
	constexpr const char *profiles[] = { "WP_SABER", "WP_TURRET", "WP_NONE", "NULL" };
	for ( const char *profile : profiles ) {
		int i = 0;
		while ( profile[ i ] ) {
			const char c = name[ i ];
			if ( ( c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c ) != profile[ i ] ) {
				break;
			}
			++i;
		}
		if ( !profile[ i ] && !name[ i ] ) {
			return true;
		}
	}
	return false;
}

// Only SP has the walker and special NPC weapon names. A point shooter
// never has the actor animation events used to inflict staff damage.
constexpr int WalkerShooterIndex( bool side, bool alternate ) {
	return side ? ( alternate ? 4 : 3 ) : 1;
}

constexpr npcAttack_t ShooterAttackJK3( bool multiplayer, weapon_t weapon, bool alternate ) {
	if ( weapon == weapon_t::WP_MELEE ) {
		return npcAttack_t::Melee;
	}
	if ( !multiplayer && AcademySpecialistWeapon( weapon ) ) {
		return NpcAttackJK3( weapon, alternate );
	}
	return alternate && weapon != weapon_t::WP_BOT_LASER ? npcAttack_t::Secondary : npcAttack_t::Primary;
}

constexpr bool ShooterLobTarget( bool multiplayer, bool hasTarget, bool enemy, bool hasPosition ) {
	return !multiplayer && hasTarget && ( enemy || hasPosition );
}

// Native spawn order groups entities by converter pass. G_Find instead
// visits the BSP slots in order. Keep the first match for equal slots.
constexpr bool EarlierShooterTarget( int candidate, int current ) {
	return candidate > 0 && ( current <= 0 || candidate < current );
}

constexpr int WeaponShooterWait( bool multiplayer, float wait, float random, float draw ) {
	return int( wait ? wait : 500.0f ) + ( multiplayer ? 0 : int( draw * random ) );
}

// The MP aim callback replaces the relative vector in pos1 with the target's
// world position before vectoangles. SP keeps the subtraction in muzzleDir.
constexpr float WeaponShooterAim( bool multiplayer, float origin, float target ) {
	return multiplayer ? target : target - origin;
}

struct shooterMuzzle_t {
	float right;
	float up;
	float forward = 12.0f;
};

constexpr shooterMuzzle_t WeaponShooterMuzzleMP( weapon_t weapon, bool academy = true ) {
	switch ( weapon ) {
		case weapon_t::WP_STUN_BATON:
		case weapon_t::WP_MELEE:
			return { 8, 0, 0 };
		case weapon_t::WP_SABER:
			return { 16, 0, 8 };
		case weapon_t::WP_BOWCASTER:
			return { 2, -6 };
		case weapon_t::WP_REPEATER:
			return { 4.5f, -6 };
		case weapon_t::WP_ROCKET_LAUNCHER:
			return { 8, academy ? -4.0f : 0.0f };
		case weapon_t::WP_THERMAL:
		case weapon_t::WP_DET_PACK:
			return { 0, -4 };
		case weapon_t::WP_TRIP_MINE:
			return { 0, -10 };
		default:
			return { 6, -6 };
	}
}
} // namespace jkx
