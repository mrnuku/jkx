// Copyright (C) 2026 JKX
#include "Objective.h"
#include "../jk3mp/SiegeRound.inl"

bool idMultiplayerGame::ObjectiveRoundMP( ) const {
	if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
		return jkx::SiegeJK3MP( );
	}
	if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK2MP || gameLocal.gameType != GAME_TDM ) {
		return false;
	}
	const idDict *map = MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
	return map && map->GetBool( "Saga" );
}

bool idMultiplayerGame::CanCompleteObjectiveMP( int side, int objective ) const {
	if ( gameLocal.isClient || !gameState || gameState->GetMPGameState( ) != GAMEON || objectiveRoundEnded ||
		 side < 1 || side > 2 || objective < 1 || objective > 16 || !ObjectiveRoundMP( ) ) {
		return false;
	}
	// Saga and Siege both leave repeat eligibility to the upstream
	// trigger. The completion bit describes state for clients and undo.
	return true;
}

void idMultiplayerGame::CompleteObjectiveMP( int side, int objective, idEntity *activator ) {
	// Target chains run first and may themselves end the round.
	if ( !CanCompleteObjectiveMP( side, objective ) ) {
		return;
	}
	const idDict *map	   = MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
	const int	  team	   = side == 1 ? TEAM_MARINE : TEAM_STROGG;
	const int	  final	   = map->GetInt( va( "siege%d_obj%d_final", side, objective ) );
	const int	  required = map->GetInt( va( "siege%d_required", side ) );
	objectiveMask[ team ] |= 1 << ( objective - 1 );
	const bool endsRound = jkx::ObjectiveEndsRoundMP( final, goalsCompleted[ team ], required );
	if ( final != -1 ) {
		++goalsCompleted[ team ];
	}
	const bool academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	if ( academy ) {
		if ( endsRound ) {
			SiegeRoundCompleteJK3MP( team, activator );
			return;
		}
		PublishSiegeStateJK3MP( );
	}
	objectiveRoundEnded = endsRound;
	for ( int i = 0; i < gameLocal.numClients; ++i ) {
		idPlayer *player = gameLocal.GetClientByNum( i );
		if ( !player || player->spectating || !IsInGame( i ) ) {
			continue;
		}
		const int points =
			jkx::ObjectivePointsMP( academy, player->team == team, player == activator, objectiveRoundEnded );
		if ( points ) {
			AddPlayerScore( player, points );
		}
	}
	const idPlayer *actor =
		activator && activator->IsType( idPlayer::Type ) ? static_cast<idPlayer *>( activator ) : NULL;
	const int slot =
		actor ? jkx::ObjectiveActivatorMP( objectiveRoundEnded, actor->team == team, actor->entityNumber ) : -1;
	if ( objectiveRoundEnded ) {
		AddTeamScore( team, 1 );
		CenterPrint( -1, "#str_41333", CPARM_TEAM, team, CPARM_INT, jkx::ObjectiveNoticeMP( 0, slot ), false );
	} else {
		CenterPrint( -1, "#str_233564", CPARM_TEAM, team, CPARM_INT, jkx::ObjectiveNoticeMP( objective, slot ), false );
	}
}
