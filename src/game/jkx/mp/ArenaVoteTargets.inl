// Copyright (C) 2026 JKX
#include "ArenaVoteTargets.h"
#include "../gamesys/CommandSubject.h"
#include "Rotation.h"

static int VoteKickNameMP( const char *name ) {
	const bool academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	// Match the unstripped name first across all occupied slots. A player
	// leaving a low slot must not hide a connected player in a higher one.
	for ( int pass = 0; pass <= ( academy ? 1 : 0 ); ++pass ) {
		for ( int i = 0; i < gameLocal.numClients && i < MAX_CLIENTS; ++i ) {
			if ( !IsValidVotePlayerSlot( i ) || !gameLocal.mpGame.IsInGame( i ) ) {
				continue;
			}
			const char *candidate = gameLocal.userInfo[ i ].GetString( "ui_name" );
			if ( pass ? jkx::StrippedVoteNameJK3MP( name, candidate )
					  : jkx::CommandNameMatchesMP( name, candidate, !academy ) ) {
				return i;
			}
		}
	}
	return -1;
}

static const char *VoteModeNameMP( const char *number ) {
	int mode = -1;
	if ( !ParseBoundedVoteInteger( number, 10, mode ) ) {
		// Academy's maintained G_VoteGametype additionally accepts names.
		// Keep the native "Team DM" spelling for the existing UI.
		if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ) {
			return "";
		}
		if ( !idStr::Icmp( number, "ffa" ) ) {
			return MPGameTypeName( GAME_DM );
		}
		if ( !idStr::Icmp( number, "tdm" ) || !idStr::Icmp( number, "tffa" ) || !idStr::Icmp( number, "team" ) ) {
			return MPGameTypeName( GAME_TDM );
		}
		if ( idStr::Icmp( number, "duel" ) ) {
			return number;
		}
		mode = 3;
	}
	switch ( jkx::VoteModeMP( gameLocal.GameVariant( ), mode ) ) {
		case jkx::voteModeMP_t::FFA:
			return MPGameTypeName( GAME_DM );
		case jkx::voteModeMP_t::DUEL:
			return gameLocal.serverInfo.GetBool( "si_powerDuel" ) &&
						   gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP
					   ? ""
					   : MPGameTypeName( GAME_DUEL );
		case jkx::voteModeMP_t::TEAM:
			return MPGameTypeName( GAME_TDM );
		case jkx::voteModeMP_t::CTF:
			return MPGameTypeName( GAME_CTF );
		default:
			return "";
	}
}

enum class votePoolMP_t {
	FREE,
	OBJECTIVE,
	TEAM,
	FLAG
};

static const char *VoteRuleMapMP( int rules, votePoolMP_t pool = votePoolMP_t::FREE ) {
	const bool flag = pool == votePoolMP_t::FLAG;
	const bool team = !flag && pool != votePoolMP_t::FREE;
	if ( !ArenaTeamsMP( ) ||
		 ( !team && gameLocal.world && gameLocal.world->spawnArgs.GetBool( "predictionArsenal" ) ) ) {
		return NULL;
	}
	const bool			 objective = team && gameLocal.mpGame.ObjectiveRoundMP( );
	const mpMapDatabase &maps	 = mpMapHost.Database( );
	const int			 current = maps.Find( gameLocal.GetMapName( ) );
	if ( !mpMapHost.InstalledArena( current ) ) {
		return NULL;
	}
	const idDict *loaded = MPMapDecl( maps.Entry( current )->hostIndex );
	if ( !loaded ) {
		return NULL;
	}
	// G_RefreshNextMap walks the authored order, wrapping once. Only
	// accept installed arenas allowed for both rotation and voting.
	const int	order	 = loaded->GetInt( "arenaOrder", "-1" );
	const int	required = MP_MAPDB_ROTATION | MP_MAPDB_VOTE;
	int			best	 = -1;
	const char *token	 = NULL;
	for ( int i = 0; i < maps.Num( ); ++i ) {
		const mpMapEntry *entry = maps.Entry( i );
		if ( !mpMapHost.InstalledArena( i ) ||
			 !maps.Supports( i, flag   ? GAME_CTF
								: team ? GAME_TDM
									   : GAME_DM ) ||
			 ( entry->flags & required ) != required ) {
			continue;
		}
		const idDict *map = MPMapDecl( entry->hostIndex );
		if ( !map || jkx::ParseGameTitle( map->GetString( "title" ) ) != gameLocal.gameTitle ) {
			continue;
		}
		if ( flag ) {
			if ( !jkx::CaptureArenaMP( gameLocal.GameVariant( ), rules != 0, map->GetBool( "CTF" ),
									   map->GetBool( "CTY" ) ) ) {
				continue;
			}
		} else if ( team ? !jkx::TeamRuleVoteMP( gameLocal.GameVariant( ), objective, gameLocal.gameTitle,
												 pool == votePoolMP_t::OBJECTIVE, map->GetBool( "Saga" ),
												 map->GetBool( "Siege" ), map->GetBool( MPGameTypeName( GAME_TDM ) ) )
						 : !jkx::FreeArenaMP( rules, gameLocal.gameTitle == jkx::GAME_JK3, map->GetBool( "DM" ),
											  map->GetBool( "Holocron" ), map->GetBool( "JediMaster" ) ) ) {
			continue;
		}
		if ( !team && current == i && !token ) {
			token = entry->token;
		}
		const int candidate = map->GetInt( "arenaOrder", "-1" );
		if ( jkx::EarlierArenaMP( order, candidate, best ) ) {
			best  = candidate;
			token = entry->token;
		}
	}
	return token;
}

static const char *VoteCaptureMapMP( bool capture ) {
	if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK2MP || jkx::CaptureYsalamiriMP( ) == capture ) {
		return NULL;
	}
	return VoteRuleMapMP( int( capture ), votePoolMP_t::FLAG );
}

bool jkx::ProposalCaptureMP( bool capture ) {
	return VoteCaptureMapMP( capture ) != NULL;
}

static const char *VoteSiegeMapJK3MP( ) {
	return gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ? VoteRuleMapMP( 0, votePoolMP_t::OBJECTIVE ) : NULL;
}

static const char *VoteTeamMapMP( const char *value ) {
	if ( !idStr::Cmp( value, "TeamFFA" ) ) {
		return VoteRuleMapMP( 0, votePoolMP_t::TEAM );
	}
	if ( !idStr::Cmp( value, "Siege" ) ) {
		return VoteSiegeMapJK3MP( );
	}
	return !idStr::Cmp( value, "Saga" ) && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2MP
			   ? VoteRuleMapMP( 0, votePoolMP_t::OBJECTIVE )
			   : NULL;
}

bool jkx::ProposalTeamModeMP( bool objective ) {
	return VoteRuleMapMP( 0, objective ? votePoolMP_t::OBJECTIVE : votePoolMP_t::TEAM ) != NULL;
}

bool jkx::ProposalFreeModeMP( int mode ) {
	return mode >= NORMAL_DM && mode <= MASTER_DM && VoteRuleMapMP( mode ) != NULL;
}

static int VoteFreeRulesMP( const char *value ) {
	return !idStr::Cmp( value, "Holocron" )		? jkx::HOLOCRON_DM
		   : !idStr::Cmp( value, "JediMaster" ) ? jkx::MASTER_DM
		   : !idStr::Cmp( value, "FFA" )		? jkx::NORMAL_DM
												: -1;
}

static const char *VoteFreeMapMP( int rules ) {
	if ( gameLocal.gameType == GAME_DM && gameLocal.serverInfo.GetInt( "si_jkRules" ) == rules ) {
		return NULL;
	}
	return VoteRuleMapMP( rules );
}

static const char *VoteDestinationMP( const char *gameType ) {
	// A previously configured relic selector belongs to ordinary rotation,
	// not to a proposal to switch from a different game type to plain FFA.
	if ( ArenaTeamsMP( ) && gameLocal.gameType != GAME_DM && gameLocal.serverInfo.GetInt( "si_jkRules" ) &&
		 !idStr::Icmp( gameType, MPGameTypeName( GAME_DM ) ) ) {
		const char *map = VoteFreeMapMP( jkx::NORMAL_DM );
		return map ? map : "";
	}
	return mpMapHost.ServerVoteArenaMap( gameType );
}

static void CommitVoteSelectorsMP( const char *gameType, int rules = jkx::NORMAL_DM, bool power = false,
								   bool capture = false ) {
	if ( !ArenaTeamsMP( ) || idStr::Icmp( si_gameType.GetString( ), gameType ) ) {
		return;
	}
	const bool					 academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const jkx::voteSelectorsMP_t selectors =
		jkx::VoteSelectorsMP( academy, !idStr::Icmp( gameType, MPGameTypeName( GAME_DM ) ),
							  !idStr::Icmp( gameType, MPGameTypeName( GAME_DUEL ) ), rules, power );
	jkx::si_jkRules.SetInteger( selectors.rules );
	if ( academy ) {
		cvarSystem->SetCVarBool( "si_powerDuel", selectors.power );
	} else {
		jkx::si_jkCTY.SetBool( capture && !idStr::Icmp( gameType, MPGameTypeName( GAME_CTF ) ) );
	}
}

static bool VoteArenaIndexMP( const mpMapDatabase &maps, int index, int mode ) {
	if ( !mpMapHost.InstalledArena( index ) || !maps.Supports( index, mode ) ) {
		return false;
	}
	const idDict *map = MPMapDecl( maps.Entry( index )->hostIndex );
	if ( mode == GAME_CTF && jkx::CaptureYsalamiriMP( ) && ( !map || !map->GetBool( "CTY" ) ) ) {
		return false;
	}
	if ( map && mode == GAME_DM && gameLocal.gameType == GAME_DM &&
		 !jkx::FreeArenaMP( jkx::ActiveSpecialRulesMP( ), gameLocal.gameTitle == jkx::GAME_JK3, map->GetBool( "DM" ),
							map->GetBool( "Holocron" ), map->GetBool( "JediMaster" ) ) ) {
		return false;
	}
	// Native Duel inherits DM maps. An arena ballot requires the actual
	// mode listed by the source .arena, not just a playable layout.
	return map && map->GetBool( MPGameTypeName( mode ) ) &&
		   jkx::ParseGameTitle( map->GetString( "title" ) ) == gameLocal.gameTitle &&
		   jkx::SameArenaRuleMP( mode == GAME_TDM, gameLocal.mpGame.ObjectiveRoundMP( ),
								 map->GetBool( gameLocal.gameTitle == jkx::GAME_JK2 ? "Saga" : "Siege" ) );
}

bool jkx::ProposalMapMP( int index ) {
	const mpMapDatabase &maps  = mpMapHost.Database( );
	const mpMapEntry	*entry = maps.Entry( index );
	return entry && ( entry->flags & MP_MAPDB_VOTE ) && VoteArenaIndexMP( maps, index, gameLocal.gameType );
}

static const char *VoteArenaTokenMP( const char *token ) {
	const mpMapDatabase &maps = mpMapHost.Database( );
	// Resolve retail short names against installed declarations of this
	// title. Never pass an untrusted alias through to the map command.
	for ( int i = 0; i < maps.Num( ); ++i ) {
		const mpMapEntry *entry = maps.Entry( i );
		const char		 *leaf	= strrchr( entry->token, '/' );
		if ( idStr::Icmp( entry->token, token ) && ( !leaf || idStr::Icmp( leaf + 1, token ) ) ) {
			continue;
		}
		const idDict *map = MPMapDecl( entry->hostIndex );
		if ( mpMapHost.InstalledArena( i ) && map &&
			 jkx::ParseGameTitle( map->GetString( "title" ) ) == gameLocal.gameTitle ) {
			return entry->token;
		}
	}
	return "";
}

static bool VoteNextArenaMP( ) {
	mpMapSelection next = { };
	next.index			= -1;
	mpMapHost.ServerPredictNext( &next );
	// A one-map rotation may legitimately select the current arena.
	return mpMapHost.VoteRotation( next ) && VoteArenaIndexMP( mpMapHost.Database( ), next.index, gameLocal.gameType );
}

static bool VoteArenaModeMP( const char *gameType, const char *map ) {
	const mpGameTypeInfo_t *mode = MPGameTypeByName( gameType );
	if ( !mode ||
		 ( mode->type != GAME_DM && mode->type != GAME_DUEL && mode->type != GAME_TDM && mode->type != GAME_CTF ) ) {
		return false;
	}
	const bool explicitMap = map != NULL;
	if ( !map ) {
		map = VoteDestinationMP( gameType );
		if ( !map ) {
			map = si_map.GetString( );
		}
	}
	const mpMapDatabase &maps  = mpMapHost.Database( );
	const int			 index = maps.Find( map );
	return VoteArenaIndexMP( maps, index, mode->type ) &&
		   ( !explicitMap || ( maps.Entry( index )->flags & MP_MAPDB_VOTE ) != 0 );
}

static bool VoteDuelModeJK3MP( bool power ) {
	return ArenaTeamsMP( ) && !gameLocal.mpGame.IsManagedMatch( ) &&
		   jkx::DuelChangeMP( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP, gameLocal.gameType == GAME_DUEL,
							  gameLocal.serverInfo.GetBool( "si_powerDuel" ), power ) &&
		   VoteArenaModeMP( MPGameTypeName( GAME_DUEL ), NULL );
}

static bool VoteRestartSecondsMP( const char *value, int &seconds ) {
	const bool academy	= gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const bool negative = value[ 0 ] == '-';
	// Parse strictly before normalizing the delay. Never forward a vote
	// argument as executable text or let milliseconds overflow the clock.
	int delay = 0;
	if ( *value && !ParseBoundedVoteInteger( value + ( negative ? 1 : 0 ), 2147483647, delay ) ) {
		return false;
	}
	seconds = jkx::RestartSecondsMP( academy, *value != 0, negative ? -delay : delay );
	return seconds <= ( 2147483647 - Max( gameLocal.time, 0 ) ) / 1000;
}

static bool VoteArenaFieldsMP( const voteStruct_t &data ) {
	if ( !ArenaTeamsMP( ) ) {
		return true;
	}
	const int flags = data.m_fieldFlags;
	if ( ( flags & VOTEFLAG_KICK ) &&
		 ( !IsValidVotePlayerSlot( data.m_kick ) || !gameLocal.mpGame.IsInGame( data.m_kick ) ) ) {
		return false;
	}
	if ( flags & VOTEFLAG_NEXTMAP ) {
		return !( flags & ( VOTEFLAG_GAMETYPE | VOTEFLAG_MAP | VOTEFLAG_RANDOMMAP ) ) && VoteNextArenaMP( );
	}
	if ( !( flags & ( VOTEFLAG_MAP | VOTEFLAG_GAMETYPE ) ) ) {
		return true;
	}
	const int mode = flags & VOTEFLAG_GAMETYPE ? MPVoteGameTypeToGameType( data.m_gameType ) : gameLocal.gameType;
	return !( flags & VOTEFLAG_RANDOMMAP ) &&
		   VoteArenaModeMP( MPGameTypeName( mode ), flags & VOTEFLAG_MAP ? data.m_map.c_str( ) : NULL );
}
