// Copyright (C) 2026 JKX
#include "SiegeClass.h"
#include "SiegeSwitch.h"

namespace jkx {
static const char *SwitchedSiegeClassJK3MP( const idDict &map, int oldSide, int newSide, const char *requested ) {
	// Review cameras clear the live loadout. Recover the class admitted
	// by ClientSpawn, including its default when no name was requested.
	const int		  oldCount = map.GetInt( va( "siege%d_classCount", oldSide ) );
	const int		  oldSlot  = SiegeClassSlot( oldCount, FindSiegeClassJK3MP( map, oldSide, requested ), false );
	const idStr		  source   = va( "siege%d_class%d_", oldSide, oldSlot );
	const char		 *name	   = map.GetString( source + "name" );
	const int		  role	   = map.GetInt( source + "playerClass", "-1" );
	const int		  count	   = map.GetInt( va( "siege%d_classCount", newSide ) );
	siegeClassMatch_t match;
	for ( int i = 1; i <= count && count <= 16; ++i ) {
		const idStr key		  = va( "siege%d_class%d_", newSide, i );
		const char *candidate = map.GetString( key + "name" );
		if ( !*candidate || map.GetInt( key + "index", "-1" ) < 0 ) {
			continue;
		}
		if ( match.Consider( i, !idStr::Icmp( name, candidate ), role, map.GetInt( key + "playerClass", "-1" ) ) ) {
			break;
		}
	}
	return match.slot ? map.GetString( va( "siege%d_class%d_name", newSide, match.slot ) ) : "none";
}
}

void idMultiplayerGame::SiegeDoTeamAssignJK3MP( ) {
	if ( !SiegeRoundJK3MP( ) ) {
		return;
	}
	const idDict *map = MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
	if ( !map ) {
		return;
	}
	idEntityPtr<idPlayer> switched[ MAX_CLIENTS ];
	for ( int i = 0; i < gameLocal.numClients; ++i ) {
		idPlayer *player = gameLocal.GetClientByNum( i );
		const int side	 = player ? SiegeDesiredTeamJK3MP( *player ) : TEAM_NONE;
		if ( side == TEAM_NONE ) {
			continue;
		}
		// SetTeamQuick(..., false) changes sides without a withdrawal,
		// death or spawn. All players are still in their review cameras.
		const int	opposite = OpposingTeam( side );
		idDict	   &info	 = *player->GetUserInfo( );
		const char *nextClass =
			jkx::SwitchedSiegeClassJK3MP( *map, side + 1, opposite + 1, info.GetString( "siegeclass" ) );
		info.Set( "siegeclass", nextClass );
		info.Set( "ui_team", teamNames[ opposite ] );
		player->team		= opposite;
		player->latchedTeam = opposite;
		switched[ i ]		= player;
	}
	// updateUI re-enters UserInfoChanged and broadcasts the new baseline.
	// Commit both rosters first and never publish for a replacement slot.
	for ( int i = 0; i < gameLocal.numClients; ++i ) {
		if ( switched[ i ].GetEntity( ) && IsInGame( i ) ) {
			cmdSystem->BufferCommandText( CMD_EXEC_NOW, va( "updateUI %d\n", i ) );
		}
	}
}
