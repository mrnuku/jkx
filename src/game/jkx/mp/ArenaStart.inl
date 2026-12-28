// Copyright (C) 2026 JKX
#include "ArenaStart.h"

namespace jkx {
static bool OrdinaryStartMP( const idPlayerStart &spot, bool siege ) {
	const char *name = spot.GetEntityDefName( );
	if ( !idStr::Icmp( name, "info_player_deathmatch" ) || !idStr::Icmp( name, "info_player_start" ) ) {
		return true;
	}
	// Both siege teams turn into deathmatch starts outside their own mode.
	const char *role = spot.spawnArgs.GetString( "arena_start" );
	return !siege &&
		   ( !idStr::Icmp( role, "info_player_siegeteam1" ) || !idStr::Icmp( role, "info_player_siegeteam2" ) );
}

static bool StartExcludedMP( idPlayer *player, const idPlayerStart &spot ) {
	return spot.spawnArgs.GetBool( player->IsBot( ) ? "nobots" : "nohumans" );
}

static idPlayerStart *CollectArenaStarts( idPlayer *player, const char *role, bool siege, bool teamPool,
										  const idVec3 &avoid, spectatorStarts_t &starts, idPlayerStart *&marked ) {
	idPlayerStart *first = NULL;
	const bool	   saga	 = teamPool && !siege && gameLocal.mpGame.ObjectiveRoundMP( );
	// Scan aliases together so equal distances and the first marked start
	// follow the authored order, including on maps mixing both spellings.
	for ( idEntity *entity = gameLocal.spawnedEntities.Next( ); entity; entity = entity->spawnNode.Next( ) ) {
		if ( entity->GetInstance( ) != player->GetInstance( ) || !entity->IsType( idPlayerStart::Type ) ) {
			continue;
		}
		idPlayerStart *spot = static_cast<idPlayerStart *>( entity );
		// Saga aliases are ordinary starts only outside Saga. A missing
		// side must retry true DM spots, never the opposing side's base.
		const char *source = spot->spawnArgs.GetString( "arena_start" );
		if ( !SagaFallbackMP( saga, !idStr::Icmp( source, "info_player_imperial" ),
							  !idStr::Icmp( source, "info_player_rebel" ) ) ) {
			continue;
		}
		if ( role ? idStr::Icmp( role, spot->GetEntityDefName( ) ) != 0 : !OrdinaryStartMP( *spot, siege ) ) {
			continue;
		}
		if ( !first || ( !teamPool && StartExcludedMP( player, *first ) && !StartExcludedMP( player, *spot ) ) ) {
			first = spot;
		}
		if ( !marked && ( spot->spawnArgs.GetInt( "q3_spawnflags" ) & 1 ) ) {
			marked = spot;
		}
		if ( !gameLocal.SpotWouldTelefrag( player, spot ) ) {
			starts.Add( spot->entityNumber, ( spot->GetPhysics( )->GetOrigin( ) - avoid ).Length( ) );
		}
	}
	return first;
}

static idPlayerStart *ArenaStartMP( idPlayer *player, bool initial, bool teamPool, bool siege ) {
	const bool		  academy  = gameLocal.GameVariant( ) == gameVariant_t::JK3MP;
	const char		 *role	   = academy && !teamPool ? ArenaStartsJK3MP( player ) : NULL;
	const idVec3	  previous = player->GetPhysics( )->GetOrigin( );
	idVec3			  avoid	   = initial || teamPool ? vec3_origin : previous;
	idPlayerStart	 *marked   = NULL;
	spectatorStarts_t starts   = { };
	idPlayerStart *first = CollectArenaStarts( player, initial ? NULL : role, siege, teamPool, avoid, starts, marked );
	if ( initial ) {
		// SelectInitialSpawnPoint tries only the first marked point. If it
		// is occupied, the first normal draw avoids the world origin.
		player->spawnArgs.SetBool( "initialSpawn", true );
		if ( marked && !gameLocal.SpotWouldTelefrag( player, marked ) ) {
			if ( !StartExcludedMP( player, *marked ) ) {
				return marked;
			}
			avoid		 = previous;
			starts.count = 0;
			first		 = CollectArenaStarts( player, role, siege, teamPool, avoid, starts, marked );
		}
	}
	// SelectDuelSpawnPoint retries ordinary starts if every role spot is
	// blocked. Only the first ordinary spot is a last-resort telefrag.
	if ( role && !starts.count ) {
		first = CollectArenaStarts( player, NULL, siege, teamPool, avoid, starts, marked );
	}
	if ( !starts.count ) {
		return first && !teamPool && StartExcludedMP( player, *first ) ? NULL : first;
	}
	int pick = gameLocal.random.RandomInt( starts.Choices( ) );
	if ( !teamPool &&
		 StartExcludedMP( player, *static_cast<idPlayerStart *>( gameLocal.entities[ starts.indices[ pick ] ] ) ) ) {
		if ( initial && avoid != previous ) {
			avoid		 = previous;
			starts.count = 0;
			CollectArenaStarts( player, role, siege, teamPool, avoid, starts, marked );
			if ( role && !starts.count ) {
				CollectArenaStarts( player, NULL, siege, teamPool, avoid, starts, marked );
			}
		}
		int allowed[ spectatorStarts_t::capacity ];
		int total	 = 0;
		int farCount = 0;
		for ( int i = 0; i < starts.count; ++i ) {
			const idPlayerStart *spot = static_cast<idPlayerStart *>( gameLocal.entities[ starts.indices[ i ] ] );
			if ( !StartExcludedMP( player, *spot ) ) {
				allowed[ total++ ] = i;
				if ( i < starts.Choices( ) ) {
					++farCount;
				}
			}
		}
		if ( !total ) {
			return NULL;
		}
		pick = allowed[ gameLocal.random.RandomInt( ArenaRetryCount( farCount, total ) ) ];
	}
	idPlayerStart *spot = static_cast<idPlayerStart *>( gameLocal.entities[ starts.indices[ pick ] ] );
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		const int source = spot->spawnArgs.GetInt( "q3_source_entity", "-1" );
		if ( gameLocal.gameType == GAME_DUEL ) {
			gameLocal.Printf( "JKX_DUEL_START slot=%d source=%d candidates=%d\n", player->entityNumber, source,
							  starts.count );
		} else if ( !teamPool ) {
			gameLocal.Printf( "JKX_ARENA_START slot=%d source=%d candidates=%d index=%d origin=%.1f,%.1f,%.1f\n",
							  player->entityNumber, source, starts.count, pick, avoid.x, avoid.y, avoid.z );
		}
	}
	return spot;
}
}
