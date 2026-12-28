// Copyright (C) 2026 JKX
#pragma once

#include "WeaponStats.h"
#include "MissionStats.h"
#include "../jk3sp/weapon/Selection.h"

namespace jkx {
static int WeaponStatIndexSP( weapon_t weapon, bool academy ) {
	if ( academy ) {
		return WeaponNumberJK3( weapon );
	}
	if ( weapon == weapon_t::WP_MELEE ) {
		return 14;
	}
	return weapon <= weapon_t::WP_STUN_BATON ? int( weapon ) : 0;
}

// A delayed hit counts for the missile's means of death, even if the player
// has switched weapons. Academy's new pistol still inflicts MOD_BRYAR.
static int WeaponDamageIndexSP( idPlayer &player, idEntity *inflictor, const char *damage ) {
	const bool academy = player.GetGameTitle( ) == GAME_JK3;
	if ( inflictor && inflictor->IsType( idProjectile::Type ) ) {
		int shooter;
		if ( inflictor->spawnArgs.GetInt( "lastEnemy", "0", shooter ) && shooter != gameLocal.GetSpawnId( &player ) &&
			 static_cast<idProjectile *>( inflictor )->GetOwner( ) == &player &&
			 jkxWeaponFire::Equipped( player ) == weapon_t::WP_SABER ) {
			return 1;
		}
	}
	static const struct {
		const char *damage;
		weapon_t weapon;
	} methods[] = {
		{ "damage_saber_1", weapon_t::WP_SABER },
		{ "damage_saber_2", weapon_t::WP_SABER },
		{ "damage_saber_3", weapon_t::WP_SABER },
		{ "damage_saber_contact", weapon_t::WP_SABER },
		{ "damage_saber_brush", weapon_t::WP_SABER },
		{ "damage_bryar_player", weapon_t::WP_BRYAR_PISTOL },
		{ "damage_bryar_imperial", weapon_t::WP_BRYAR_PISTOL },
		{ "damage_e11_player", weapon_t::WP_BLASTER },
		{ "damage_e11_guard", weapon_t::WP_BLASTER },
		{ "disruptor_damage", weapon_t::WP_DISRUPTOR },
		{ "disruptor_alt_damage", weapon_t::WP_DISRUPTOR },
		{ "bowcaster_damage", weapon_t::WP_BOWCASTER },
		{ "repeater_primary_damage", weapon_t::WP_REPEATER },
		{ "repeater_alt_damage", weapon_t::WP_REPEATER },
		{ "demp2_damage", weapon_t::WP_DEMP2 },
		{ "demp2_pulse_damage", weapon_t::WP_DEMP2 },
		{ "flechette_pellet_damage", weapon_t::WP_FLECHETTE },
		{ "flechette_grenade_damage", weapon_t::WP_FLECHETTE },
		{ "rocket_damage", weapon_t::WP_ROCKET_LAUNCHER },
		{ "thermal_direct", weapon_t::WP_THERMAL },
		{ "thermal_damage", weapon_t::WP_THERMAL },
		{ "tripmine_damage", weapon_t::WP_TRIP_MINE },
		{ "detpack_damage", weapon_t::WP_DET_PACK },
		{ "concussion_damage", weapon_t::WP_CONCUSSION },
		{ "concussion_alt_damage", weapon_t::WP_CONCUSSION },
		{ "concussion_splash", weapon_t::WP_CONCUSSION }
	};
	for ( int i = 0; i < int( sizeof( methods ) / sizeof( methods[ 0 ] ) ); ++i ) {
		if ( !idStr::Icmp( methods[ i ].damage, damage ) ) {
			return WeaponStatIndexSP( methods[ i ].weapon, academy );
		}
	}
	if ( !idStr::Icmp( damage, "damage_stun_baton" ) || !idStr::Icmp( damage, "damage_stun_baton_breakable" ) ||
		 !idStr::Icmp( damage, "damage_baton" ) || !idStr::Icmp( damage, "academy_melee_damage" ) ||
		 !idStr::Icmp( damage, "academy_heavy_melee_damage" ) ) {
		const weapon_t weapon = jkxWeaponFire::Equipped( player );
		if ( weapon == weapon_t::WP_STUN_BATON || weapon == weapon_t::WP_MELEE ) {
			return WeaponStatIndexSP( weapon, academy );
		}
	}
	return 0;
}

static void AddWeaponUsageSP( idPlayer &player, int number, int points ) {
	if ( number > 0 && points > 0 ) {
		const idStr key = va( "missionStatsWeaponUsed%d", number );
		const int prior = Max( 0, player.spawnArgs.GetInt( key ) );
		player.spawnArgs.SetInt( key, prior + Min( points, idMath::INT_MAX - prior ) );
	}
}

void TrackWeaponUsageSP( idEntity *attacker, idEntity *inflictor, idEntity &victim, const char *damage, int points ) {
	if ( gameLocal.isMultiplayer || points <= 0 || !attacker || attacker == &victim || attacker->entityNumber != 0 ||
		 attacker->GetGameTitle( ) == TITLE_UNSET || !attacker->IsType( idPlayer::Type ) ) {
		return;
	}
	idPlayer &player = *static_cast<idPlayer *>( attacker );
	AddWeaponUsageSP( player, WeaponDamageIndexSP( player, inflictor, damage ), points );
}

static int ActiveWeaponIndexSP( idPlayer &player ) {
	const bool academy = player.GetGameTitle( ) == GAME_JK3;
	const rvVehicle *ride = player.GetVehicleController( ).GetVehicle( );
	if ( ride && ride->IsType( jkxEmplaced::Type ) ) {
		return academy ? 19 : 15;
	}
	if ( ride && ride->IsType( jkxMount::Type ) ) {
		if ( ride->spawnArgs.GetBool( "legacy_walker" ) ) {
			return ( academy ? 15 : 18 ) + int( ride->spawnArgs.GetBool( "sideGuns" ) );
		}
		return ride->spawnArgs.GetInt( "riderWeapon" );
	}
	return WeaponStatIndexSP( jkxWeaponFire::Equipped( player ), academy );
}

static void UpdateWeaponTimeSP( idPlayer &player ) {
	// Even an unused saber counts as acquired in the mission report.
	if ( player.spawnArgs.GetInt( "missionStatsWeaponUsed1" ) <= 0 ) {
		const int slot = player.GetWeaponIndex( "weapon_saber" );
		if ( slot >= 0 && slot < MAX_WEAPONS && slot < 32 && ( player.inventory.weapons & ( 1u << slot ) ) &&
			 !idStr::Icmp( player.spawnArgs.GetString( va( "def_weapon%d", slot ) ), "weapon_saber" ) ) {
			player.spawnArgs.SetInt( "missionStatsWeaponUsed1", 1 );
		}
	}
	// ClientTimerActions samples at the second boundary, not on a switch.
	// An unarmed second consumes time too. Only the score crosses maps.
	int residual = player.spawnArgs.GetInt( "weaponTimeResidual" );
	const int seconds = WeaponUseTimeSP( residual, gameLocal.msec );
	player.spawnArgs.SetInt( "weaponTimeResidual", residual );
	if ( seconds > 0 ) {
		AddWeaponUsageSP( player, ActiveWeaponIndexSP( player ), seconds );
	}
}

static void TransferMissionStatsSP( const idDict &source, idDict &destination, bool keep ) {
	TransferCombatTotalsSP( source, destination, keep );
	const char *prefixes[] = { "missionStats", "forceUsed_" };
	for ( const char *prefix : prefixes ) {
		for ( const idKeyValue *entry = source.MatchPrefix( prefix ); entry; entry = source.MatchPrefix( prefix, entry ) ) {
			if ( keep ) {
				destination.Set( entry->GetKey( ), entry->GetValue( ) );
			} else {
				destination.Delete( entry->GetKey( ) );
			}
		}
	}
}
} // namespace jkx
