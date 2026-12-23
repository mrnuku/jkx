#include "SiegeWave.h"
#include "../ai/Capture.h"

static idCVar g_siegeRespawn( "g_siegeRespawn", "20",
							  CVAR_GAME | CVAR_INTEGER | CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_NOCHEAT,
							  "Seconds between Siege reinforcement waves, zero disables waves", 0, 2147483 );

bool idMultiplayerGame::AdvanceSiegeWaveJK3MP( ) {
	// A wave can already be in progress when the countdown ends.
	// RebaseCompetitivePauseFrame shifts its origin during a timeout.
	const int  now	 = gameLocal.time;
	const int  delay = jkx::SiegeWaveDelayJK3MP( g_siegeRespawn.GetInteger( ) );
	const bool due	 = jkx::SiegeWaveDueJK3MP( now, siegeLastWave, siegeWaveDelay );
	if ( due || !siegeWaveDelay || !delay ) {
		siegeLastWave  = now;
		siegeWaveDelay = delay;
	}
	return due || !delay;
}

bool idMultiplayerGame::SiegeWaitingJK3MP( const idPlayer &player ) const {
	const int slot = player.entityNumber;
	return slot >= 0 && slot < MAX_CLIENTS && siegeRecruits[ slot ].GetEntity( ) == &player;
}

bool idMultiplayerGame::SiegeWaitJK3MP( idPlayer &player, bool release ) {
	idEntityPtr<idPlayer> &waiting = siegeRecruits[ player.entityNumber ];
	if ( SiegeDesiredTeamJK3MP( player ) == TEAM_NONE ) {
		waiting = NULL;
		return false;
	}
	// G_RunFrame releases only previous requests. A death processed on
	// the same tick as a wave has to wait for the following one.
	if ( player.spectating && waiting.GetEntity( ) == &player ) {
		if ( release ) {
			waiting = NULL;
			SiegeRespawnJK3MP( player );
		}
		return true;
	}
	if ( !siegeWaveDelay || player.spectating || !player.pfl.dead ) {
		return false;
	}
	if ( player.allowedToRespawn && !jkx::CapturedJK3( player ) &&
		 jkx::SiegeQueueJK3MP( gameLocal.time, player.minRespawnTime, WantRespawn( &player ) ) ) {
		// Native spectating removes the body and loadout without changing
		// the accepted team. Track that specific occupant, not a slot flag.
		waiting = &player;
		player.ServerSpectate( true );
	}
	return true;
}
