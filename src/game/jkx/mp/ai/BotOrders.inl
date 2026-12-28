// Copyright (C) 2026 JKX
#include "BotOrders.h"

// g_saga.c associates Imperial/Team1 with the first objective group.
// Timed rounds can change the players on a side, not its authored orders.
static int BotObjectiveSideMP( const idPlayer &self ) {
	return self.team == TEAM_MARINE ? 1 : self.team == TEAM_STROGG ? 2 : 0;
}

int BotObjectiveFlagMP( const idPlayer &self ) {
	return jkx::BotAttackFlagMP( BotObjectiveSideMP( self ) );
}

static bool BotObjectiveTeammateMP( const idPlayer &self, int slot ) {
	const idPlayer *member = gameLocal.GetClientByNum( slot );
	// Include dead teammates awaiting a respawn, as both releases do.
	return member && !member->spectating && member->team == self.team &&
		   member->GetInstance( ) == self.GetInstance( ) && gameLocal.mpGame.IsInGame( slot );
}

int BotObjectiveRoleMP( idPlayer &self ) {
	const int side = BotObjectiveSideMP( self );
	if ( !side || !gameLocal.mpGame.ObjectiveRoundMP( ) ) {
		return 0;
	}
	const idDict *map		= MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
	const bool	  attacking = map && map->GetInt( va( "siege%d_attackers", side ) ) != 0;
	jkxBot		 &state		= jkxBot::ForClient( self.entityNumber );
	int			  teammates = 0;
	int			  defenders = 0;
	if ( !attacking ) {
		// Saga_CountTeammates and Siege_CountTeammates include humans.
		// CountDefenders only counts bots and observes this provisional role.
		state.siegeState = jkx::botObjectiveDefend;
		for ( int i = 0; i < gameLocal.numClients; i++ ) {
			if ( !BotObjectiveTeammateMP( self, i ) ) {
				continue;
			}
			teammates++;
			if ( botManager.IsBot( i ) && jkxBot::ForClient( i ).siegeState == jkx::botObjectiveDefend ) {
				defenders++;
			}
		}
	}
	state.siegeState = jkx::BotChooseObjectiveMP( attacking, teammates, defenders, state.stateForced );
	return state.siegeState;
}

static void CommanderBotSiegeAI( idPlayer &self ) {
	// CommanderBotSagaAI and CommanderBotSiegeAI consider every allied
	// nonleader, not just followers who already point to this commander.
	int squad[ MAX_CLIENTS ];
	int available = 0;
	int commanded = 0;
	int teammates = 0;
	for ( int i = 0; i < gameLocal.numClients; i++ ) {
		if ( !BotObjectiveTeammateMP( self, i ) ) {
			continue;
		}
		teammates++;
		if ( !botManager.IsBot( i ) ) {
			continue;
		}
		const jkxBot &bot = jkxBot::ForClient( i );
		if ( !bot.isSquadLeader ) {
			if ( bot.stateForced ) {
				commanded++;
			} else {
				squad[ available++ ] = i;
			}
		}
	}
	const int role = jkxBot::ForClient( self.entityNumber ).siegeState;
	for ( int i = 0; i < available && jkx::BotIssueObjectiveMP( teammates, commanded ); i++ ) {
		jkxBot &bot		= jkxBot::ForClient( squad[ i ] );
		bot.stateForced = role;
		bot.siegeState	= role;
		commanded++;
	}
}
