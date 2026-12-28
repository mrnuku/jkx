// Copyright (C) 2026 JKX
#include "BotSquad.h"

static bool BotSquadMemberMP( const idPlayer &self, const idPlayer *other ) {
	return other && !other->spectating && self.GetInstance( ) == other->GetInstance( ) &&
		   gameLocal.mpGame.IsInGame( other->entityNumber );
}

static bool BotLeaderMatchMP( const idPlayer &self, const idPlayer *leader ) {
	if ( !BotSquadMemberMP( self, leader ) ) {
		return false;
	}
	// GetLoveLevel > 1 may make a bot follow a friend outside teamplay.
	// It never lets an attachment override a team assignment.
	const bool teamplay = gameLocal.IsTeamGame( );
	return jkx::BotLeaderEligibleMP(
		jkxMultiplayerPlayer::OnSameTeam( self, *leader ), teamplay,
		!teamplay && !jkxBotPersonality::PassLovedOneCheck( self.entityNumber, leader->entityNumber ) );
}

idPlayer *jkx::BotFollowLeaderMP( const idPlayer &self ) {
	idPlayer *leader = jkxBot::ForClient( self.entityNumber ).squadLeader.GetEntity( );
	return leader && leader->health > 0 && BotLeaderMatchMP( self, leader ) ? leader : NULL;
}

static void BotScanForLeader( idPlayer &self, jkxBot &state ) {
	if ( state.isSquadLeader ) {
		state.squadLeader = NULL;
		return;
	}
	if ( BotLeaderMatchMP( self, state.squadLeader.GetEntity( ) ) ) {
		return;
	}
	state.squadLeader = NULL;
	// Automatic recruitment only looks for bot leaders, in slot order.
	for ( int i = 0; i < gameLocal.numClients; i++ ) {
		if ( i == self.entityNumber || !botManager.IsBot( i ) || !jkxBot::ForClient( i ).isSquadLeader ) {
			continue;
		}
		idPlayer *candidate = gameLocal.GetClientByNum( i );
		if ( BotLeaderMatchMP( self, candidate ) ) {
			state.squadLeader = candidate;
			return;
		}
	}
	state.isSquadLeader = state.squadCannotLead < gameLocal.time;
}

static void CommanderBotTeamplayAI( idPlayer &self, jkxBot &state ) {
	idPlayer *danger	  = NULL;
	bool	  foundLeader = false;
	int		  squad[ MAX_CLIENTS ];
	int		  count = 0;
	for ( int i = 0; i < gameLocal.numClients; i++ ) {
		idPlayer *member = gameLocal.GetClientByNum( i );
		if ( !BotSquadMemberMP( self, member ) || !jkxMultiplayerPlayer::OnSameTeam( self, *member ) ) {
			continue;
		}
		// The leader considers humans as well as bots, keeping the first
		// slot on equal health. Only bots receive the resulting orders.
		if ( jkx::BotNeedsHelpMP( member->health, danger ? danger->health : 50 ) ) {
			danger = member;
		}
		if ( !botManager.IsBot( i ) ) {
			continue;
		}
		jkxBot &bot = jkxBot::ForClient( i );
		if ( bot.isSquadLeader && !foundLeader ) {
			foundLeader = true;
		} else {
			bot.isSquadLeader = false;
			squad[ count++ ]  = i;
		}
	}

	bool	  helped = false;
	const int now	 = gameLocal.time;
	for ( int i = 0; i < count; i++ ) {
		jkxBot &bot = jkxBot::ForClient( squad[ i ] );
		if ( bot.stateForced ) {
			continue;
		}
		const jkx::botTeamState_t order = jkx::BotSquadOrderMP( bot.teamplayState, danger != NULL, helped );
		if ( order == jkx::botTeamState_t::assisting ) {
			bot.squadLeader = danger;
			helped			= true;
		} else if ( bot.teamplayState == jkx::botTeamState_t::assisting ) {
			bot.squadLeader = &self;
		}
		bot.teamplayState = order;
		// Both releases relinquish leadership even when the recipient
		// isn't following and therefore doesn't get a regroup order.
		if ( state.squadRegroupInterval < now &&
			 jkx::BotRegroupMP( now, state.squadRegroupInterval, 1 + gameLocal.random.RandomInt( 10 ) ) ) {
			if ( bot.teamplayState == jkx::botTeamState_t::following ) {
				bot.teamplayState = jkx::botTeamState_t::regroup;
			}
			state.isSquadLeader		   = false;
			state.squadCannotLead	   = now + 500;
			state.squadRegroupInterval = now + 45000 + gameLocal.random.RandomInt( 20001 );
		}
	}
}

static void BotDoTeamplayAI( jkxBot &state ) {
	if ( state.stateForced > 0 && state.stateForced <= static_cast<int>( jkx::botTeamState_t::regroup ) ) {
		state.teamplayState = static_cast<jkx::botTeamState_t>( state.stateForced );
	}
	if ( state.teamplayState == jkx::botTeamState_t::regroup ) {
		state.squadLeader	= NULL;
		state.isSquadLeader = false;
	}
}

static void CommanderBotAI( idPlayer &self, jkxBot &state ) {
	if ( !state.isSquadLeader ) {
		BotDoTeamplayAI( state );
	} else if ( gameLocal.gameType == GAME_CTF ) {
		jkxBotRoute::CommanderBotCTFAI( &self );
	} else if ( gameLocal.mpGame.ObjectiveRoundMP( ) ) {
		CommanderBotSiegeAI( self );
	} else if ( gameLocal.gameType == GAME_TDM ) {
		CommanderBotTeamplayAI( self, state );
	}
}
