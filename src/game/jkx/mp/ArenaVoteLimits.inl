// Copyright (C) 2026 JKX
#include "ArenaVoteLimits.h"

namespace jkx {
// The releases defaulted to 1 (all). OpenJK's mask uses -1 for that same
// policy. Outcast still treats every nonzero value as enabled.
static idCVar g_allowVote( "g_allowVote", "-1", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER | CVAR_SERVERINFO,
						   "Permit arena votes (Academy uses the toggleallowvote mask)" );

static int VoteMaskMP( ) {
	return gameLocal.isClient ? gameLocal.serverInfo.GetInt( "g_allowVote", "-1" ) : g_allowVote.GetInteger( );
}

bool AllowVoteMP( ) {
	return gameLocal.serverInfo.GetBool( "si_allowVoting" ) && ( !ArenaTeamsMP( ) || VoteMaskMP( ) != 0 );
}

bool VoteCommandMP( int option ) {
	if ( !ArenaTeamsMP( ) ) {
		return true;
	}
	return VoteOptionMP( gameLocal.GameVariant( ), VoteMaskMP( ), option,
						 MPGameTypeHasAny( gameLocal.gameType, GTF_CAPTURELIMIT ), SiegeJK3MP( ) );
}

bool VoteFieldsMP( int fields ) {
	if ( !ArenaTeamsMP( ) ) {
		return !( fields & warmupVoteFlag );
	}
	// Both forms of kick are resolved to an authenticated slot before the
	// request crosses the network. The native mute vote shares its payload.
	if ( ( fields & VOTEFLAG_KICK ) && !( fields & VOTEFLAG_MUTE ) && !VoteCommandMP( VOTE_CLIENTKICK_MP ) &&
		 !VoteCommandMP( VOTE_KICK_MP ) ) {
		return false;
	}
	const int flags[] = { VOTEFLAG_CAPTURELIMIT, 0,
						  VOTEFLAG_FRAGLIMIT,	 warmupVoteFlag,
						  VOTEFLAG_GAMETYPE,	 0,
						  VOTEFLAG_MAP,			 VOTEFLAG_RESTART,
						  VOTEFLAG_NEXTMAP,		 VOTEFLAG_TIMELIMIT };
	for ( int i = 0; i < VOTE_OPTIONS_MP; ++i ) {
		if ( ( fields & flags[ i ] ) && !VoteCommandMP( i ) ) {
			return false;
		}
	}
	return true;
}

void ToggleAllowVote_f( const idCmdArgs &args ) {
	if ( !gameLocal.isServer || !ArenaTeamsMP( ) || gameLocal.GameVariant( ) != gameVariant_t::JK3MP ) {
		return;
	}
	static const char *const names[] = { "capturelimit", "clientkick", "fraglimit",	  "g_doWarmup", "g_gametype",
										 "kick",		 "map",		   "map_restart", "nextmap",	"timelimit" };
	if ( args.Argc( ) == 1 ) {
		for ( int i = 0; i < VOTE_OPTIONS_MP; ++i ) {
			common->Printf( "%2d [%c] %s\n", i, ( VoteMaskMP( ) & ( 1 << i ) ) ? 'X' : ' ', names[ i ] );
		}
		return;
	}
	int index;
	if ( args.Argc( ) != 2 || !ParseVoteIntegerRange( args.Argv( 1 ), 0, VOTE_OPTIONS_MP - 1, index ) ) {
		return;
	}
	const int mask = ToggleVoteJK3MP( VoteMaskMP( ), index );
	g_allowVote.SetInteger( mask );
	common->Printf( "%2d [%c] %s\n", index, ( mask & ( 1 << index ) ) ? 'X' : ' ', names[ index ] );
}
}
