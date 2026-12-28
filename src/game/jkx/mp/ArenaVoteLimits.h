// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

class idCmdArgs;

namespace jkx {
// Indices are the server console's toggleallowvote order in OpenJK.
enum voteOptionMP_t {
	VOTE_CAPS_MP,
	VOTE_CLIENTKICK_MP,
	VOTE_FRAGS_MP,
	VOTE_WARMUP_MP,
	VOTE_MODE_MP,
	VOTE_KICK_MP,
	VOTE_MAP_MP,
	VOTE_RESTART_MP,
	VOTE_NEXTMAP_MP,
	VOTE_TIME_MP,
	VOTE_OPTIONS_MP
};

constexpr int ToggleVoteJK3MP( int mask, int index ) {
	return index < 0 || index >= VOTE_OPTIONS_MP ? mask : ( mask & ( ( 1 << VOTE_OPTIONS_MP ) - 1 ) ) ^ ( 1 << index );
}

constexpr bool VoteOptionMP( gameVariant_t variant, int mask, int option, bool capture, bool siege ) {
	if ( option < 0 || option >= VOTE_OPTIONS_MP ) {
		return false;
	}
	// Both releases used a single switch. Academy's maintained command
	// table additionally filters the individual option and current mode.
	if ( variant == gameVariant_t::JK2MP ) {
		return mask != 0;
	}
	if ( variant != gameVariant_t::JK3MP || !( mask & ( 1 << option ) ) ) {
		return false;
	}
	switch ( option ) {
		case VOTE_CAPS_MP:
			return capture;
		case VOTE_FRAGS_MP:
			return !capture && !siege;
		case VOTE_TIME_MP:
			return !siege;
		default:
			return true;
	}
}

// Keep warmup on the existing single-value channel, outside the packed
// payload and its field count. si_voteFlags uses one bit per option.
constexpr int warmupVoteFlag = 1 << 25;

bool AllowVoteMP( );
bool VoteCommandMP( int option );
bool VoteFieldsMP( int fields );
void ToggleAllowVote_f( const idCmdArgs &args );
}
