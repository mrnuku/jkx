// Copyright (C) 2026 JKX
#include "BotHearing.h"
#include "../ItemDefinitions.h"

namespace jkx {
// Server-only player-state events. Keep human emitters too, independently
// of the bot roster and of client-side sound playback or command replay.
static botHearingMP_t botHearing[ MAX_CLIENTS ];

void ResetBotHearingMP( int slot ) {
	if ( gameLocal.isServer && slot >= 0 && slot < MAX_CLIENTS ) {
		botHearing[ slot ] = botHearingMP_t( );
	}
}

void BotSoundEventMP( int slot, botSoundMP_t event ) {
	if ( gameLocal.isServer && slot >= 0 && slot < MAX_CLIENTS ) {
		botHearing[ slot ].AddEvent( event );
	}
}

void BotPickupSoundMP( int slot, arenaItemType_t type ) {
	if ( !gameLocal.isServer || slot < 0 || slot >= MAX_CLIENTS ) {
		return;
	}
	const bool userChoice = type == arenaItemType_t::HOLDABLE || type == arenaItemType_t::TEAM;
	const bool predict	  = gameLocal.userInfo[ slot ].GetInt( "cg_predictItems" ) != 0;
	if ( BotPickupEventMP( type == arenaItemType_t::POWERUP, userChoice, predict ) ) {
		BotSoundEventMP( slot, botSoundMP_t::Other );
	}
}

void BotForceSoundMP( int slot, bool lightning ) {
	if ( gameLocal.isServer && slot >= 0 && slot < MAX_CLIENTS ) {
		botHearing[ slot ].Force( gameLocal.time, lightning );
	}
}

void BotFootstepMP( int slot, int commandTime ) {
	if ( gameLocal.isServer && slot >= 0 && slot < MAX_CLIENTS ) {
		botHearing[ slot ].Footstep( commandTime );
	}
}

void UpdateEventTrackerMP( ) {
	for ( int i = 0; i < gameLocal.numClients && i < MAX_CLIENTS; i++ ) {
		botHearing[ i ].Track( gameLocal.time );
	}
}

bool BotCanHearMP( const jkxMultiplayerPlayer &enemy, float distance, bool hidden ) {
	const int slot = enemy.entityNumber;
	return slot >= 0 && slot < MAX_CLIENTS && botHearing[ slot ].Heard( gameLocal.time, distance, hidden );
}
} // namespace jkx
