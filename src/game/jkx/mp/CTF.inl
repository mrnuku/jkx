// Copyright (C) 2026 JKX
// Included by Game_local.cpp. The active side chooses a retail pool before Q4 places the player.
#include "../jk3mp/SiegeClass.h"
#include "ArenaStart.h"

namespace jkx {
static idPlayerStart *SelectRandomTeamSpawnPoint( idPlayer *player, const idList<idPlayerStart *> &starts, bool siege,
												  bool saga ) {
	const char *role = player->team == TEAM_MARINE
						   ? ( player->useInitialSpawns ? "team_CTF_redplayer" : "team_CTF_redspawn" )
						   : ( player->useInitialSpawns ? "team_CTF_blueplayer" : "team_CTF_bluespawn" );
	if ( saga ) {
		// SelectSagaSpawnPoint uses the same side for initial and repeat spawns.
		role = player->team == TEAM_MARINE ? "info_player_imperial" : "info_player_rebel";
	} else if ( siege ) {
		role = SiegeSpawnRole( player->team );
	}
	// Raven SelectRandomTeamSpawnPoint filters disabled Siege starts because several
	// sets can coexist. Remember the first matching point before filtering for the
	// exhausted-pool fallback, even when no point in the group is enabled.
	idPlayerStart					 *first = NULL;
	idStaticList<idPlayerStart *, 32> available;
	for ( int i = 0; i < starts.Num( ) && available.Num( ) < 32; ++i ) {
		idPlayerStart *spot = starts[ i ];
		if ( spot->GetInstance( ) != player->GetInstance( ) ||
			 idStr::Icmp( spot->spawnArgs.GetString( "arena_start" ), role ) ) {
			continue;
		}
		if ( !first ) {
			first = spot;
		}
		if ( ( !siege || !spot->spawnArgs.GetBool( "startoff" ) ) && !gameLocal.SpotWouldTelefrag( player, spot ) ) {
			available.Append( spot );
		}
	}
	int matches = 0;
	if ( siege && available.Num( ) ) {
		const idDict *map  = MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
		const int	  side = player->team == TEAM_MARINE ? 1 : 2;
		const int	  slot = map ? RequestedSiegeClassJK3MP( *player, *map, side ) : 0;
		if ( slot ) {
			const char *name = map->GetString( va( "siege%d_class%d_name", side, slot ) );
			for ( int i = 0; *name && i < available.Num( ); ++i ) {
				if ( !idStr::Icmp( name, available[ i ]->spawnArgs.GetString( "idealclass" ) ) ) {
					++matches;
				}
			}
		}
	}
	const int	   count  = SiegeStartCount( available.Num( ), matches );
	idPlayerStart *chosen = count ? available[ gameLocal.random.RandomInt( count ) ] : first;
	if ( chosen && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_%s_START slot=%d team=%d role=%s entity=%s candidates=%d\n",
						  saga	  ? "SAGA"
						  : siege ? "SIEGE"
								  : "CTF",
						  player->entityNumber, player->team, role, chosen->GetName( ), available.Num( ) );
	}
	return chosen;
}
}
