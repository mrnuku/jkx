#include "Spawn.h"

namespace jkx {
static bool SpotWouldTelefrag( const idEntity &spot, const idPlayer *player ) {
	// Both SP games test living client bodies on any team, including NPCs.
	// The source spot is the Raven origin, 24 units above the player's feet.
	idVec3 mins = spot.spawnArgs.GetVector( "mins" );
	idVec3 maxs = spot.spawnArgs.GetVector( "maxs" );
	if ( mins == vec3_origin ) {
		mins.Set( -16, -16, -24 );
	}
	if ( maxs == vec3_origin ) {
		maxs.Set( 16, 16, 40 );
	}
	const idBounds bounds = idBounds( mins, maxs ).Translate( spot.GetPhysics( )->GetOrigin( ) );
	return SpawnOccupied( spot, bounds, player );
}

bool SpawnOccupied( const idEntity &spot, const idBounds &bounds, const idEntity *ignore ) {
	idEntity	  *touch[ MAX_GENTITIES ];
	const int	   count = gameLocal.EntitiesTouchingBounds( &spot, bounds, CONTENTS_BODY, touch, MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		const idEntity *hit = touch[ i ];
		if ( hit != ignore && hit->IsType( idActor::GetClassType( ) ) && hit->health > 0 ) {
			return true;
		}
	}
	return false;
}

static idEntity *SelectCampaignStart( const idPlayer *player ) {
	const char *destination = "";
	if ( player && player->entityNumber >= 0 && player->entityNumber < MAX_CLIENTS ) {
		const idDict &arrival = gameLocal.persistentPlayerInfo[ player->entityNumber ];
		if ( ParseGameTitle( arrival.GetString( "mission_title" ) ) == gameLocal.CampaignTitle( ) &&
			 !idStr::IcmpPath( arrival.GetString( "spawnmap" ), gameLocal.GetMapName( ) ) ) {
			destination = arrival.GetString( "spawntarget" );
		}
	}
	const idVec3	 avoidPoint = player ? player->GetPhysics( )->GetOrigin( ) : vec3_origin;
	campaignStarts_t starts;
	// SP_info_player_start aliases both kinds of start in original map order.
	for ( idEntity *spot = gameLocal.spawnedEntities.Next( ); spot; spot = spot->spawnNode.Next( ) ) {
		const char *classname = spot->GetEntityDefName( );
		if ( idStr::Icmp( classname, "info_player_start" ) && idStr::Icmp( classname, "info_player_deathmatch" ) ) {
			continue;
		}
		const char *targetName = spot->spawnArgs.GetString( "source_targetname" );
		if ( *destination ) {
			// G_ChangeMap explicitly chose an entry. Never reroll it or
			// silently use the default start if the destination is missing.
			if ( !idStr::Icmp( targetName, destination ) ) {
				return spot;
			}
			continue;
		}
		const bool	named	 = *targetName != '\0';
		const float distance = ( spot->GetPhysics( )->GetOrigin( ) - avoidPoint ).LengthSqr( );
		const bool	occupied = !named && starts.count < starts.capacity && SpotWouldTelefrag( *spot, player );
		starts.Consider( spot->entityNumber, named, distance, occupied );
	}
	if ( *destination ) {
		gameLocal.Error( "Couldn't find spawntarget '%s' in %s", destination, gameLocal.GetMapName( ) );
	}
	return gameLocal.FindEntity( starts.Select( gameLocal.random ) );
}
} // namespace jkx
