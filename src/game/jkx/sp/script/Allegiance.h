// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
inline void SetScriptTeamSP( idActor &actor, bool playerTeam, int value ) {
	const int		  sides[] = { -1, AITEAM_MARINE, AITEAM_STROGG, AITEAM_NEUTRAL };
	const char *const teams[] = { "free", "player", "enemy", "neutral" };
	if ( playerTeam ) {
		// The SDK has no separate TEAM_FREE list. Keep the Raven
		// allegiance for perception and use neutral bookkeeping.
		const bool registered = actor.teamNode.InList( );
		if ( registered ) {
			aiManager.RemoveTeammate( &actor );
		}
		actor.spawnArgs.Set( "npc_team", teams[ value ] );
		actor.team = value == 0 ? AITEAM_NEUTRAL : sides[ value ];
		if ( registered ) {
			aiManager.AddTeammate( &actor );
		}
	} else {
		actor.spawnArgs.Set( "npc_enemy_team", teams[ value ] );
		actor.spawnArgs.SetInt( "script_enemy_team", sides[ value ] );
	}
}

inline void CheckPlayerDarkSideJK3( idPlayer &player ) {
	if ( player.spawnArgs.GetInt( "obj_alignment" ) != 2 ) {
		return;
	}
	// G_CheckPlayerDarkSide changes both allegiances. Existing blades
	// change color immediately without replacing the user's hilt choices.
	SetScriptTeamSP( player, true, 0 );
	SetScriptTeamSP( player, false, 0 );
	if ( cvarSystem->GetCVarBool( "g_saberDarkSideSaberColor" ) ) {
		for ( int slot = 1; slot <= 2; ++slot ) {
			for ( int blade = 1; blade <= 8; ++blade ) {
				player.spawnArgs.Set( va( "sab_color%d_%d", slot, blade ), "red" );
			}
		}
	}
}
}
