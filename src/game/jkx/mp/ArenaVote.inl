// Copyright (C) 2026 JKX
// CalculateRanks excludes bots. In Academy, Duel and Power Duel count
// spectators too. Outcast keeps challengers outside the electorate.
static bool ArenaVoterMP( idPlayer *player ) {
	const bool duel = gameLocal.gameType == GAME_DUEL;
	if ( duel && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
		return true;
	}
	return !player->wantSpectate && ( !duel || gameLocal.mpGame.IsRankedParticipant( player ) );
}

void idMultiplayerGame::WithdrawVoteMP( int slot ) {
	if ( vote == VOTE_NONE || voteExecTime || slot < 0 || slot >= MAX_CLIENTS ||
		 gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ) {
		return;
	}
	// OpenJK G_ClearVote removes the actual choice, once, before the
	// slot can be reused. Red to blue moves keep the global choice.
	const playerVote_t previous = playerState[ slot ].vote;
	playerState[ slot ].vote	= PLAYER_VOTE_NONE;
	if ( previous == PLAYER_VOTE_YES && yesVotes > 0 ) {
		yesVotes--;
	} else if ( previous == PLAYER_VOTE_NO && noVotes > 0 ) {
		noVotes--;
	} else {
		return;
	}
	ClientUpdateVote( VOTE_UPDATE, yesVotes, noVotes, currentVoteData );
}

void idMultiplayerGame::CheckArenaVoteMP( ) {
	// Both games consult the current ranks, even if a player joined
	// after the vote started. Outcast preserves previously cast totals.
	voteEligibleCount = 0;
	for ( int i = 0; i < gameLocal.numClients; i++ ) {
		if ( IsEligibleVotePlayerSlot( i ) ) {
			voteEligibleCount++;
		} else if ( playerState[ i ].vote == PLAYER_VOTE_YES || playerState[ i ].vote == PLAYER_VOTE_NO ) {
			// A waiting player can opt out without entering spectator physics again.
			WithdrawVoteMP( i );
		}
	}
	const bool					academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const jkx::teamDecisionMP_t result =
		jkx::VoteDecisionMP( gameLocal.time, voteTimeOut, voteEligibleCount, yesVotes, noVotes, academy );
	if ( result == jkx::teamDecisionMP_t::PASS ) {
		voteExecTime = gameLocal.time + 3000;
		ClientUpdateVote( VOTE_PASSED, yesVotes, noVotes, currentVoteData );
	} else if ( result == jkx::teamDecisionMP_t::FAIL ) {
		ClientUpdateVote( VOTE_FAILED, yesVotes, noVotes, currentVoteData );
		vote = VOTE_NONE;
	}
}
