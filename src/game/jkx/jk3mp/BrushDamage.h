#pragma once

#include "BrushPolicy.h"
#include "Siege.h"

namespace jkx {
inline bool ProtectedBrush( const idEntity &brush, const idEntity *attacker ) {
	const int protectedTeam = brush.spawnArgs.GetInt( "teamnodmg" );
	if ( !attacker || !protectedTeam ) {
		return false;
	}
	// Raven G_Damage also protects objectives from another brush on the
	// same side. Use the attacking brush's protected team, not teamowner.
	const int side = attacker->IsType( idPlayer::Type )
						 ? ( static_cast<const idPlayer *>( attacker )->team == TEAM_MARINE ? 1 : 2 )
						 : attacker->spawnArgs.GetInt( "teamnodmg" );
	return BrushTeamProtected( SiegeJK3MP( ), cvarSystem->GetCVarBool( "g_ff_objectives" ), protectedTeam, side );
}

inline bool BrushDamageAllowed( const char *name, bool heavy ) {
	const char *const excluded[] = { "damage_bryar_player", "damage_bryar_imperial", "demp2_damage",
									 "demp2_pulse_damage", "damage_arena_punch" };
	for ( const char *damage : excluded ) {
		if ( !idStr::Icmp( name, damage ) ) {
			return false;
		}
	}
	if ( !heavy ) {
		return true;
	}
	const char *const allowed[] = { "damage_saber_brush",
									"damage_saber_1",
									"damage_saber_2",
									"damage_saber_3",
									"rocket_damage",
									"concussion_damage",
									"concussion_alt_damage",
									"repeater_alt_damage",
									"flechette_grenade_damage",
									"thermal_direct",
									"thermal_damage",
									"damage_arena_thermal",
									"tripmine_damage",
									"detpack_damage",
									"damage_moverCrush",
									"damage_telefrag",
									"damage_mover_crush",
									"damage_target_telefrag",
									"damage_arena_emplaced_heavy",
									"damage_eweb",
									"damage_arena_turret_turbo",
									"damage_arena_turret_turbo_splash" };
	for ( const char *damage : allowed ) {
		if ( !idStr::Icmp( name, damage ) ) {
			return true;
		}
	}
	return false;
}

inline bool BrushPain( idEntity &brush, idEntity *attacker, int &painDebounceTime ) {
	if ( painDebounceTime < 0 || painDebounceTime > gameLocal.time || !attacker ||
		 !attacker->IsType( idPlayer::Type ) ) {
		return false;
	}
	const char *target = brush.spawnArgs.GetString( "paintarget" );
	if ( !target[ 0 ] ) {
		return false;
	}
	const int wait	 = brush.spawnArgs.GetInt( "wait" );
	painDebounceTime = wait == -1 ? -1 : gameLocal.time + wait;
	brush.ActivateNamedTargets( target, brush.GetName( ), attacker );
	return true;
}
}
