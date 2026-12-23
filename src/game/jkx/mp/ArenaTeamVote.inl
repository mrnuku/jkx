// Included after ArenaTeam.inl. A team ballot is independent of the
// server-wide vote and may be in progress on both sides at once.
#include "ArenaVoteLimits.h"
#include "../gamesys/CommandSubject.h"

static void CleanTeamVoteNameMP( const char *name, char ( &clean )[ 36 ], bool academy ) {
	// Q_CleanStr after the MAX_NETNAME copy. Academy recognizes only
	// the eight palette digits, Outcast any non-escaped colour byte.
	int length = 0;
	for ( int i = 0; i < 35 && name[ i ]; i++ ) {
		const char ch = name[ i ];
		if ( ch == '^' && i < 34 && name[ i + 1 ] && name[ i + 1 ] != '^' &&
			 ( !academy || ( name[ i + 1 ] >= '0' && name[ i + 1 ] <= '7' ) ) ) {
			i++;
		} else if ( ch >= ' ' && ch <= '~' ) {
			clean[ length++ ] = ch;
		}
	}
	clean[ length ] = '\0';
}

static int VoteCandidateMP( const idPlayer &caller, const char *subject, bool academy ) {
	if ( !subject[ 0 ] ) {
		return caller.entityNumber;
	}
	if ( jkx::TeamVoteSlotMP( subject ) ) {
		// Slot nominations check activity here. SetLeader rechecks the
		// team when the ballot passes, including changes while voting.
		const int slot = jkx::CommandSlotMP( subject, gameLocal.numClients );
		return slot >= 0 && gameLocal.mpGame.IsInGame( slot ) && gameLocal.GetClientByNum( slot ) ? slot : -1;
	}
	char requested[ 36 ];
	CleanTeamVoteNameMP( subject, requested, academy );
	for ( int i = 0; i < gameLocal.numClients; i++ ) {
		if ( TeamMemberMP( caller.team, i ) ) {
			char name[ 36 ];
			CleanTeamVoteNameMP( gameLocal.userInfo[ i ].GetString( "ui_name" ), name, academy );
			if ( !idStr::Icmp( requested, name ) ) {
				return i;
			}
		}
	}
	return -1;
}

static void TeamVoteNoticeMP( int side, const char *sender, const char *key, int candidate ) {
	for ( int i = 0; i < gameLocal.numClients; i++ ) {
		if ( TeamMemberMP( side, i ) && !botManager.IsBot( i ) ) {
			gameLocal.ServerSendChatMessage( i, sender, key, va( " (leader %d)", candidate ) );
		}
	}
}

void idMultiplayerGame::ProcessTeamVoteMP( int slot, bool call, const char *argument ) {
	if ( !gameLocal.isServer || !ArenaTeamsMP( ) || !gameLocal.IsTeamGame( ) || !gameState ||
		 gameState->GetMPGameState( ) == GAMEREVIEW || gameState->GetMPGameState( ) == NEXTGAME || slot < 0 ||
		 slot >= gameLocal.numClients || !IsInGame( slot ) || botManager.IsBot( slot ) ) {
		return;
	}
	idPlayer *caller = gameLocal.GetClientByNum( slot );
	// Both commands check sessionTeam, not tempSpectate. Temporary
	// spectators retain their side while waiting for a Siege respawn.
	if ( !caller || caller->team < 0 || caller->team >= TEAM_MAX || caller->wantSpectate || caller->IsFakeClient( ) ) {
		return;
	}
	const int		   side	   = caller->team;
	const bool		   academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	jkx::teamVoteMP_t &ballot  = teamVotesMP[ side ];
	if ( call ) {
		// Neither release increments pers.teamVoteCount. Do not charge
		// team nominations to the global vote allowance.
		if ( !jkx::AllowVoteMP( ) || ballot.candidate >= 0 || strpbrk( argument, ";\r\n" ) ) {
			return;
		}
		const int candidate = VoteCandidateMP( *caller, argument, academy );
		if ( candidate < 0 ) {
			return;
		}
		ballot = { candidate, gameLocal.GetSpawnId( gameLocal.entities[ candidate ] ), gameLocal.time + 30000, 1, 0 };
		for ( int i = 0; i < gameLocal.numClients; i++ ) {
			idPlayer *member = TeamMemberMP( side, i );
			if ( member ) {
				member->spawnArgs.SetInt( "teamVoted", i == slot ? 1 : 0 );
				member->spawnArgs.SetInt( "teamVoteSide", side );
			}
		}
		TeamVoteNoticeMP( side, gameLocal.userInfo[ slot ].GetString( "ui_name" ), "#str_104288", candidate );
	} else if ( ballot.candidate >= 0 && gameLocal.time < ballot.deadline &&
				!caller->spawnArgs.GetInt( "teamVoted" ) ) {
		const bool yes = jkx::AffirmativeMP( academy, argument );
		caller->spawnArgs.SetInt( "teamVoted", yes ? 1 : 2 );
		caller->spawnArgs.SetInt( "teamVoteSide", side );
		if ( yes ) {
			ballot.yes++;
		} else {
			ballot.no++;
		}
	}
}

void idMultiplayerGame::WithdrawTeamVoteMP( int slot, int oldTeam ) {
	// OpenJK's G_ClearTeamVote removes the actual choice from the old
	// side. Outcast retains its tally as the population changes.
	if ( !gameLocal.isServer || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP || oldTeam < 0 ||
		 oldTeam >= TEAM_MAX || slot < 0 || slot >= gameLocal.numClients ) {
		return;
	}
	idPlayer		  *member = gameLocal.GetClientByNum( slot );
	jkx::teamVoteMP_t &ballot = teamVotesMP[ oldTeam ];
	if ( member && member->spawnArgs.GetInt( "teamVoteSide", "-1" ) == oldTeam ) {
		if ( ballot.candidate >= 0 ) {
			ballot.Withdraw( member->spawnArgs.GetInt( "teamVoted" ) );
		}
		member->spawnArgs.Delete( "teamVoted" );
		member->spawnArgs.Delete( "teamVoteSide" );
	}
}

void idMultiplayerGame::CheckTeamVotesMP( ) {
	if ( !gameLocal.isServer || !gameLocal.IsTeamGame( ) || !ArenaTeamsMP( ) ) {
		return;
	}
	const bool academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	for ( int side = 0; side < TEAM_MAX; side++ ) {
		jkx::teamVoteMP_t &ballot = teamVotesMP[ side ];
		if ( ballot.candidate < 0 ) {
			continue;
		}
		int humans = 0;
		for ( int i = 0; i < gameLocal.numClients; i++ ) {
			if ( TeamMemberMP( side, i ) && !botManager.IsBot( i ) ) {
				humans++;
			} else if ( academy && IsValidVotePlayerSlot( i ) ) {
				// Siege spectators can leave their side while already waiting for a wave.
				WithdrawTeamVoteMP( i, side );
			}
		}
		const jkx::teamDecisionMP_t decision = ballot.Decision( gameLocal.time, humans, academy );
		if ( decision == jkx::teamDecisionMP_t::WAIT ) {
			continue;
		}
		const bool passed = decision == jkx::teamDecisionMP_t::PASS;
		TeamVoteNoticeMP( side, "server", passed ? "#str_104277" : "#str_104278", ballot.candidate );
		// Academy still reports the result, but comments out SetLeader.
		// Never promote a new occupant of a disconnected nominee's slot.
		if ( passed && !academy && TeamMemberMP( side, ballot.candidate ) &&
			 gameLocal.GetSpawnId( gameLocal.entities[ ballot.candidate ] ) == ballot.spawnId ) {
			SetLeaderMP( side, ballot.candidate );
		}
		ballot = jkx::teamVoteMP_t( );
	}
}
