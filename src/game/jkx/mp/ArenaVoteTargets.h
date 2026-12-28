// Copyright (C) 2026 JKX
#pragma once
#include "../GameVariant.h"

namespace jkx {
bool ProposalMapMP( int index );
bool ProposalFreeModeMP( int mode );
bool ProposalTeamModeMP( bool objective );
bool ProposalCaptureMP( bool ysalamiri );

// Neither Cmd_CallVote_f excludes the current map. A map-only arena
// ballot can reload it without changing the configured rotation.
constexpr bool VoteCurrentMapMP( bool arena, bool mapOnly ) {
	return arena && mapOnly;
}

enum class voteModeMP_t {
	INVALID,
	FFA,
	DUEL,
	TEAM,
	CTF
};

// Raven's g_gametype replaces the entire previous mode. A native packed
// ballot can only name ordinary DM or Duel, never an arena submode.
struct voteSelectorsMP_t {
	int	 rules;
	bool power;
};

constexpr voteSelectorsMP_t VoteSelectorsMP( bool academy, bool free, bool duel, int rules, bool power ) {
	return { free ? rules : 0, academy && duel && power };
}

// GT_SINGLE_PLAYER moves one slot in Academy. Power Duel and Siege need
// additional ruleset state, so never alias either to its packed transport.
constexpr voteModeMP_t VoteModeMP( gameVariant_t variant, int mode ) {
	const bool academy = variant == gameVariant_t::JK3MP;
	if ( !academy && variant != gameVariant_t::JK2MP ) {
		return voteModeMP_t::INVALID;
	}
	if ( mode == 0 ) {
		return voteModeMP_t::FFA;
	}
	if ( mode == 3 ) {
		return voteModeMP_t::DUEL;
	}
	if ( mode == ( academy ? 6 : 5 ) ) {
		return voteModeMP_t::TEAM;
	}
	return mode == ( academy ? 8 : 7 ) ? voteModeMP_t::CTF : voteModeMP_t::INVALID;
}

// Only an explicit change to Academy Siege can evict the bot population.
// An ordinary Team DM map ballot must retain its original ruleset.
constexpr bool SiegeVoteMP( gameVariant_t variant, bool currentSiege, gameTitle_t title, bool siege, bool team ) {
	return variant == gameVariant_t::JK3MP && !currentSiege && title == GAME_JK3 && siege && team;
}

// Both objective modes run on Team DM. The explicit return selector
// is valid only while actually playing the corresponding objective.
constexpr bool TeamRuleVoteMP( gameVariant_t variant, bool currentObjective, gameTitle_t title, bool objective,
							   bool saga, bool siege, bool team ) {
	if ( !team || ( saga && siege ) || currentObjective == objective ) {
		return false;
	}
	if ( variant == gameVariant_t::JK2MP ) {
		return title == GAME_JK2 && !siege && saga == objective;
	}
	if ( objective ) {
		return SiegeVoteMP( variant, currentObjective, title, siege, team );
	}
	return variant == gameVariant_t::JK3MP && title == GAME_JK3 && !saga && !siege;
}

// Academy SanitizeString2 is the case-sensitive fallback after the
// ordinary name comparison. The UI cuts each raw name at 31 bytes.
constexpr int StrippedVoteCharJK3MP( const char *name, int &i ) {
	while ( i < 31 && name[ i ] ) {
		const int ch = static_cast<unsigned char>( name[ i++ ] );
		if ( ch == '^' ) {
			if ( name[ i ] >= '0' && name[ i ] <= '9' ) {
				++i;
			}
		} else if ( ch >= 32 ) {
			return ch;
		}
	}
	return 0;
}

constexpr bool StrippedVoteNameJK3MP( const char *name, const char *candidate ) {
	int i  = 0;
	int j  = 0;
	int ch = 0;
	do {
		ch = StrippedVoteCharJK3MP( name, i );
		if ( ch != StrippedVoteCharJK3MP( candidate, j ) ) {
			return false;
		}
	} while ( ch );
	return j != 0 && i != 0;
}
} // namespace jkx
