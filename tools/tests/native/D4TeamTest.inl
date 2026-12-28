// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ArenaTeamVote.h"

static_assert( jkx::AffirmativeMP( false, "yes" ) );
static_assert( !jkx::AffirmativeMP( false, "Yes" ) );
static_assert( !jkx::AffirmativeMP( false, "1" ) );
static_assert( jkx::AffirmativeMP( false, "xY" ) );
static_assert( jkx::AffirmativeMP( false, "x1" ) );
static_assert( !jkx::AffirmativeMP( false, "" ) );
static_assert( jkx::AffirmativeMP( true, "Y" ) );
static_assert( jkx::AffirmativeMP( true, "1" ) );
static_assert( !jkx::AffirmativeMP( true, "x1" ) );
static_assert( !jkx::TeamVoteSlotMP( "" ) );
static_assert( jkx::TeamVoteSlotMP( "0" ) );
static_assert( jkx::TeamVoteSlotMP( "31" ) );
static_assert( !jkx::TeamVoteSlotMP( "3PO" ) );
static_assert( !jkx::TeamVoteSlotMP( "12A" ) );
static_assert( jkx::TeamVoteSlotMP( "012A" ) );

constexpr bool CheckTeamVoteMP( ) {
	jkx::teamVoteMP_t ballot = { 3, 10, 31000, 1, 1 };
	if ( ballot.Decision( 30000, 3, false ) != jkx::teamDecisionMP_t::FAIL ||
		 ballot.Decision( 30000, 3, true ) != jkx::teamDecisionMP_t::WAIT ||
		 ballot.Decision( 30000, 2, true ) != jkx::teamDecisionMP_t::FAIL ) {
		return false;
	}
	ballot.Withdraw( 2 );
	if ( ballot.no != 0 || ballot.Decision( 30999, 1, true ) != jkx::teamDecisionMP_t::PASS ||
		 ballot.Decision( 31000, 1, true ) != jkx::teamDecisionMP_t::FAIL ||
		 ballot.Decision( 30999, 2, true ) != jkx::teamDecisionMP_t::WAIT ) {
		return false;
	}
	ballot.Withdraw( 1 );
	return ballot.yes == 0 && ballot.Decision( 30999, 2, true ) == jkx::teamDecisionMP_t::FAIL;
}

static_assert( CheckTeamVoteMP( ) );

constexpr bool CheckTeamVoteNoticeMP( ) {
	jkx::teamVoteMP_t ballot   = { 1, 21, 31000, 1, 0 };
	jkx::teamVoteMP_t received = ballot;
	if ( !ballot.ValidNotice( 2 ) || ballot.ValidNotice( 1 ) || !ballot.SameVote( received ) ) {
		return false;
	}
	received.spawnId++;
	if ( ballot.SameVote( received ) ) {
		return false;
	}
	received = ballot;
	received.no++;
	return !received.SameVote( ballot ) && !jkx::teamVoteMP_t( ).ValidNotice( 2 );
}

static_assert( CheckTeamVoteNoticeMP( ) );
