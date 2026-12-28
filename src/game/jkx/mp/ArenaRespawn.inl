// Copyright (C) 2026 JKX
#include "ArenaRespawn.h"
#include "Pickup.h"
#include "../jk3mp/Siege.h"

namespace jkx {
static const int MAX_PICKUP_SECONDS = idMath::INT_MAX / 1000;
static idCVar g_weaponRespawn( "g_weaponRespawn", "5", CVAR_GAME | CVAR_INTEGER | CVAR_NOCHEAT,
								"Arena weapon pickup respawn time in seconds", -MAX_PICKUP_SECONDS, MAX_PICKUP_SECONDS );
static idCVar g_adaptRespawn( "g_adaptRespawn", "1", CVAR_GAME | CVAR_BOOL | CVAR_NOCHEAT,
							  "Scale arena pickup respawn times by the number of active players" );

static const arenaItemDef_t *ArenaMapItem( const idItem &item ) {
	if ( !gameLocal.isMultiplayer || item.spawnArgs.GetBool( "dropped" ) ||
		 idStr::Icmp( item.spawnArgs.GetString( "classname" ), "arena_pickup" ) ) {
		return NULL;
	}
	const gameVariant_t variant = gameLocal.GameVariant( );
	return variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP
			   ? FindItemMP( item.spawnArgs.GetString( "arena_item" ), variant == gameVariant_t::JK3MP )
			   : NULL;
}

static int PickupDelayMP( const idItem &item, const arenaItemDef_t &definition ) {
	const bool academy = gameLocal.GameVariant( ) == gameVariant_t::JK3MP;
	const bool team = gameLocal.gameType == GAME_TDM && !SiegeJK3MP( );
	const int seconds = ArenaRespawnBase( definition, academy, team, g_weaponRespawn.GetInteger( ) );
	if ( !AdaptivePickupMP( definition ) ) {
		return seconds;
	}
	int playing = 0;
	if ( g_adaptRespawn.GetBool( ) ) {
		for ( int i = 0; i < gameLocal.numClients; i++ ) {
			const idPlayer *player = gameLocal.GetClientByNum( i );
			if ( player && gameLocal.mpGame.IsInGame( i ) && !player->spectating &&
				 player->GetInstance( ) == item.GetInstance( ) ) {
				playing++;
			}
		}
	}
	return AdjustRespawnTimeMP( seconds, g_adaptRespawn.GetBool( ), playing );
}

static int PickupTimerMP( const idItem &item, const arenaItemDef_t &definition, int adjusted ) {
	// Older conversions flattened explicit wait and the default into respawn.
	// A nonstandard value still identifies an override in those maps.
	const idDict &args = item.spawnArgs;
	const int base = ArenaRespawnBase( definition, gameLocal.GameVariant( ) == gameVariant_t::JK3MP, false, 5 );
	const float legacy = args.GetFloat( "respawn" );
	const float wait = args.FindKey( "arena_wait" ) ? args.GetFloat( "arena_wait" ) : legacy != base ? legacy : 0;
	const float random = args.GetFloat( "arena_random" );
	const float draw = wait != -1.0f && random ? gameLocal.random.CRandomFloat( ) : 0.0f;
	// Keep both float-to-int conversions and the native millisecond deadline in range.
	const int seconds = ArenaRespawnTime( adjusted, idMath::ClampFloat( -MAX_PICKUP_SECONDS, MAX_PICKUP_SECONDS, wait ),
										 idMath::ClampFloat( -MAX_PICKUP_SECONDS, MAX_PICKUP_SECONDS, random ), draw );
	return Min( seconds, ( idMath::INT_MAX - Max( gameLocal.time, 0 ) ) / 1000 );
}

static bool SamePickupTeam( const idItem &item, const idEntity &other, const char *team ) {
	return other.GetInstance( ) == item.GetInstance( ) && other.IsType( idItem::Type ) &&
		   !idStr::Cmp( team, other.spawnArgs.GetString( "arena_team" ) ) &&
		   ArenaMapItem( static_cast<const idItem &>( other ) );
}

static void JoinPickupTeam( idItem &item ) {
	const char *team = item.spawnArgs.GetString( "arena_team" );
	if ( !gameLocal.isServer || !*team || !ArenaMapItem( item ) ) {
		return;
	}
	for ( idEntity *other = gameLocal.spawnedEntities.Next( ); other && other != &item; other = other->spawnNode.Next( ) ) {
		if ( !SamePickupTeam( item, *other, team ) ) {
			continue;
		}
		// G_FindTeams transfers every slave's targetname to the master.
		const char *name = item.spawnArgs.GetString( "source_targetname" );
		if ( *name ) {
			other->spawnArgs.Set( "source_targetname", name );
			other->spawnArgs.SetBool( "triggerFirst", true );
			other->Hide( );
			item.spawnArgs.Delete( "source_targetname" );
		}
		item.spawnArgs.SetBool( "start_off", true );
		break;
	}
}

static idItem *RespawnMemberMP( idItem &item ) {
	const char *team = item.spawnArgs.GetString( "arena_team" );
	if ( !*team ) {
		return &item;
	}
	idList<idItem *> members;
	for ( idEntity *other = gameLocal.spawnedEntities.Next( ); other; other = other->spawnNode.Next( ) ) {
		if ( SamePickupTeam( item, *other, team ) ) {
			members.Append( static_cast<idItem *>( other ) );
		}
	}
	const int count = members.Num( );
	return count ? members[ ArenaTeamIndex( count, gameLocal.random.RandomInt( count ) ) ] : &item;
}
}
