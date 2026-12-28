// Copyright (C) 2026 JKX
#pragma once

#include "Accuracy.h"

namespace jkx {
inline bool LogAccuracyHit( const idEntity &target, const idPlayer &attacker ) {
	const bool player = target.IsType( idPlayer::Type );
	const bool client = player || ( !gameLocal.isMultiplayer && target.IsType( idAI::Type ) );
	bool sameTeam = false;
	if ( gameLocal.isMultiplayer && player ) {
		sameTeam = jkxMultiplayerPlayer::OnSameTeam( attacker, static_cast<const idPlayer &>( target ) );
	} else if ( client ) {
		sameTeam = attacker.team == static_cast<const idActor &>( target ).team;
	}
	return LogAccuracyHit( target.fl.takedamage, &target == &attacker, client, true, target.health, sameTeam );
}

inline bool MountedAccuracyWeapon( const char *damage ) {
	// The generic energy/explosive MODs count only on the walker's guns.
	return !idStr::Icmp( damage, "emplaced_damage" ) || !idStr::Icmp( damage, "legacy_shot_main_hit" ) ||
		   !idStr::Icmp( damage, "legacy_shot_side_hit" ) || !idStr::Icmp( damage, "legacy_shot_rocket_hit" ) ||
		   !idStr::Icmp( damage, "mount_atst_laser_hit" ) || !idStr::Icmp( damage, "mount_atst_rocket_hit" );
}

inline bool AccuracyLoggableDamage( gameTitle_t title, const char *damage ) {
	// Use the shot's converted damage identity. The owner may have changed
	// weapons while the bolt was airborne.
	return !idStr::Icmp( damage, "damage_bryar_player" ) || !idStr::Icmp( damage, "damage_e11_player" ) ||
		   !idStr::Icmp( damage, "bowcaster_damage" ) || !idStr::Icmp( damage, "rocket_damage" ) ||
		   !idStr::Icmp( damage, "repeater_primary_damage" ) || !idStr::Icmp( damage, "demp2_damage" ) ||
		   !idStr::Icmp( damage, "flechette_pellet_damage" ) || MountedAccuracyWeapon( damage ) ||
		   ( title == GAME_JK3 && !idStr::Icmp( damage, "concussion_damage" ) );
}

inline void RecordMissionShots( idPlayer &player, int count ) {
	player.AddProjectilesFired( 1 );
	if ( count > 0 ) {
		player.spawnArgs.SetInt( "missionStatsShotsFired", player.spawnArgs.GetInt( "missionStatsShotsFired" ) + count );
	}
}

inline void RecordMissileAccuracySP( idPlayer &player, const idEntity &target, const char *damage ) {
	if ( LogAccuracyHit( target, player ) ) {
		player.AddProjectileHits( 1 );
	}
	// G_MissileImpact tracks the mission counter separately from
	// PERS_ACCURACY_HITS. A damageable prop also qualifies for the former.
	if ( ( target.fl.takedamage || target.IsType( idActor::Type ) ) &&
		 AccuracyLoggableDamage( player.GetGameTitle( ), damage ) ) {
		player.spawnArgs.SetInt( "missionStatsHits", player.spawnArgs.GetInt( "missionStatsHits" ) + 1 );
	}
}
} // namespace jkx
