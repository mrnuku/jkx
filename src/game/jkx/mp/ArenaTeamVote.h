// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr int teamVoteBytesMP = 128;

constexpr bool AffirmativeMP( bool academy, const char *text ) {
	// Both releases read the second byte for 'Y' and '1'. OpenJK
	// corrected Academy to inspect the first byte for all three.
	if ( !text[ 0 ] ) {
		return false;
	}
	const char alternative = text[ academy ? 0 : 1 ];
	return text[ 0 ] == 'y' || alternative == 'Y' || alternative == '1';
}

constexpr bool TeamVoteSlotMP( const char *subject ) {
	// Cmd_CallTeamVote accepts a digit prefix as a slot only after
	// three digits. Shorter prefixes such as "3PO" remain names.
	for ( int i = 0; i < 3; i++ ) {
		if ( !subject[ i ] ) {
			return i > 0;
		}
		if ( subject[ i ] < '0' || subject[ i ] > '9' ) {
			return false;
		}
	}
	return true;
}

enum class teamDecisionMP_t {
	WAIT,
	PASS,
	FAIL
};

constexpr teamDecisionMP_t VoteDecisionMP( int now, int deadline, int humans, int yes, int no, bool academy ) {
	if ( now >= deadline || ( academy && !yes && !no ) ) {
		return teamDecisionMP_t::FAIL;
	}
	if ( yes > humans / 2 ) {
		return teamDecisionMP_t::PASS;
	}
	// With three eligible voters one no still allows two yes votes.
	// Retain the release's early rejection in Outcast.
	return no >= ( humans + ( academy ? 1 : 0 ) ) / 2 ? teamDecisionMP_t::FAIL : teamDecisionMP_t::WAIT;
}

struct teamVoteMP_t {
	constexpr bool SameVote( const teamVoteMP_t &other ) const {
		return candidate == other.candidate && spawnId == other.spawnId && deadline == other.deadline &&
			   yes == other.yes && no == other.no;
	}

	constexpr bool ValidNotice( int maxClients ) const {
		return candidate >= 0 && candidate < maxClients && deadline > 0 && yes >= 0 && yes <= 255 && no >= 0 &&
			   no <= 255;
	}

	int candidate = -1;
	int spawnId	  = 0;
	int deadline  = 0;
	int yes		  = 0;
	int no		  = 0;

	constexpr void Withdraw( int choice ) {
		if ( choice == 1 && yes > 0 ) {
			yes--;
		} else if ( choice == 2 && no > 0 ) {
			no--;
		}
	}

	constexpr teamDecisionMP_t Decision( int now, int humans, bool academy ) const {
		return VoteDecisionMP( now, deadline, humans, yes, no, academy );
	}
};
}
