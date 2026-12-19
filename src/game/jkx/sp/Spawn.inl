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
	idEntity	  *touch[ MAX_GENTITIES ];
	const int	   count = gameLocal.EntitiesTouchingBounds( &spot, bounds, CONTENTS_BODY, touch, MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		const idEntity *hit = touch[ i ];
		if ( hit != player && hit->IsType( idActor::GetClassType( ) ) && hit->health > 0 ) {
			return true;
		}
	}
	return false;
}

static idEntity *SelectCampaignStart( const idPlayer *player ) {
	const idVec3	 avoidPoint = player ? player->GetPhysics( )->GetOrigin( ) : vec3_origin;
	campaignStarts_t starts;
	// SP_info_player_start aliases both kinds of start in original map order.
	for ( idEntity *spot = gameLocal.spawnedEntities.Next( ); spot; spot = spot->spawnNode.Next( ) ) {
		const char *classname = spot->GetEntityDefName( );
		if ( idStr::Icmp( classname, "info_player_start" ) && idStr::Icmp( classname, "info_player_deathmatch" ) ) {
			continue;
		}
		const bool	named	 = *spot->spawnArgs.GetString( "source_targetname" ) != '\0';
		const float distance = ( spot->GetPhysics( )->GetOrigin( ) - avoidPoint ).LengthSqr( );
		const bool	occupied = !named && starts.count < starts.capacity && SpotWouldTelefrag( *spot, player );
		starts.Consider( spot->entityNumber, named, distance, occupied );
	}
	return gameLocal.FindEntity( starts.Select( gameLocal.random ) );
}
} // namespace jkx
