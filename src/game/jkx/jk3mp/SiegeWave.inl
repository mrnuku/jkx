// Copyright (C) 2026 JKX
#include "SiegeWave.h"
#include "../ai/Capture.h"

static idCVar g_siegeRespawn( "g_siegeRespawn", "20",
							  CVAR_GAME | CVAR_INTEGER | CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_NOCHEAT,
							  "Seconds between Siege reinforcement waves, zero disables waves", 0, 2147483 );

// EV_SIEGESPEC carries the next wave deadline for its owner. Keep the
// deadline and the queued spawn IDs together through reliable cvar updates.
// Both peers rebase matchStartedTime during timeouts, so the offset is stable.
static idCVar g_siegeRecruits( "g_siegeRecruits", "", CVAR_GAME | CVAR_NETWORKSYNC | CVAR_ROM,
							   "Siege reinforcement offset and queued player spawn IDs" );

int idMultiplayerGame::SiegeElapsedJK3MP( ) const {
	return Max( 0, gameLocal.time - matchStartedTime );
}

void idMultiplayerGame::PublishSiegeWaveJK3MP( ) {
	idStr recruits;
	if ( siegeWaveDelay && !objectiveRoundEnded ) {
		for ( int i = 0; i < MAX_CLIENTS; i++ ) {
			if ( !siegeRecruits[ i ].GetEntity( ) ) {
				continue;
			}
			if ( recruits.IsEmpty( ) ) {
				const int offset = siegeLastWave - matchStartedTime;
				recruits		 = va( "%d:", Min( offset, idMath::INT_MAX - siegeWaveDelay ) + siegeWaveDelay );
			}
			recruits += va( "%d:", siegeRecruits[ i ].GetSpawnId( ) );
		}
	}
	if ( recruits.Cmp( g_siegeRecruits.GetString( ) ) ) {
		g_siegeRecruits.SetString( recruits.c_str( ) );
	}
}

int idMultiplayerGame::SiegeReinforcementJK3MP( const idPlayer &viewer ) const {
	if ( &viewer != gameLocal.GetLocalPlayer( ) || viewer.IsFakeClient( ) || !viewer.spectating ||
		 viewer.wantSpectate ) {
		return -1;
	}
	const char *recruits = g_siegeRecruits.GetString( );
	if ( !*recruits || idStr::FindText( recruits, va( ":%d:", gameLocal.GetSpawnId( &viewer ) ) ) < 0 ) {
		return -1;
	}
	return Max( 0, atoi( recruits ) - SiegeElapsedJK3MP( ) );
}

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
