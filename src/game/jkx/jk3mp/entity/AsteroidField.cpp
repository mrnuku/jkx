// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../OutcastRandom.h"
#include "../../entity/PeriodicMover.h"
#include "AsteroidField.h"
#include "AsteroidPolicy.h"

static const idEventDef EV_AsteroidPopulate( "<asteroidPopulate>" );

CLASS_DECLARATION( idEntity, jkxAsteroidField )
EVENT( EV_AsteroidPopulate, jkxAsteroidField::Event_Populate )
END_CLASS

void jkxAsteroidField::Spawn( ) {
	GetPhysics( )->SetContents( 0 );
	if ( !gameLocal.isServer || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ) {
		return;
	}
	if ( !spawnArgs.GetInt( "count" ) ) {
		health = 20;
	}
	PostEventMS( &EV_AsteroidPopulate, 100 );
}

int jkxAsteroidField::CountAsteroids( ) const {
	int		  count = 0;
	const int owner = gameLocal.GetSpawnId( this );
	for ( idEntity *entity = gameLocal.spawnedEntities.Next( ); entity; entity = entity->spawnNode.Next( ) ) {
		if ( entity->GetInstance( ) == GetInstance( ) && entity->IsType( jkxPeriodicMover::Type ) &&
			 entity->spawnArgs.GetInt( "asteroid_owner", "0" ) == owner ) {
			++count;
		}
	}
	return count;
}

const idEntity *jkxAsteroidField::PickRandomAsteroid( ) const {
	const char *target = spawnArgs.GetString( "source_target" );
	if ( !*target ) {
		return NULL;
	}
	// G_Find walks source order. Native brush entities can be emitted in
	// a different order, and destroyed templates must drop out immediately.
	idList<const idEntity *> templates;
	for ( idEntity *entity = gameLocal.spawnedEntities.Next( ); entity; entity = entity->spawnNode.Next( ) ) {
		if ( entity->GetInstance( ) != GetInstance( ) || !entity->IsType( jkxPeriodicMover::Type ) ||
			 !entity->spawnArgs.GetString( "asteroid_def" )[ 0 ] || entity->spawnArgs.FindKey( "asteroid_owner" ) ||
			 idStr::Icmp( entity->spawnArgs.GetString( "source_targetname" ), target ) ) {
			continue;
		}
		const int source = entity->spawnArgs.GetInt( "q3_source_entity", "-1" );
		int		  index	 = templates.Num( );
		while ( index && templates[ index - 1 ]->spawnArgs.GetInt( "q3_source_entity", "-1" ) > source ) {
			--index;
		}
		templates.Insert( entity, index );
	}
	if ( !jkx::CanPickAsteroid( templates.Num( ) ) ) {
		return NULL;
	}
	const int pick = jk2::RandomInteger( gameLocal.random, templates.Num( ) );
	return templates[ pick ];
}

bool jkxAsteroidField::SpawnAsteroid( ) {
	// RegisterEntity fails fatally when a custom field exhausts the arena.
	// Leave the population pending until a native slot becomes available.
	int slot = Max( gameLocal.minSpawnIndex, gameLocal.firstFreeIndex );
	while ( slot < ENTITYNUM_MAX_NORMAL && gameLocal.entities[ slot ] ) {
		++slot;
	}
	if ( slot >= ENTITYNUM_MAX_NORMAL ) {
		return false;
	}
	const float		base   = jkx::AsteroidSpeed( spawnArgs.GetFloat( "speed" ) );
	const float		speed  = jk2::RandomFloat( gameLocal.random, base * 0.25f, base * 2.0f );
	const idEntity *source = PickRandomAsteroid( );
	if ( !source || !( speed > 0 ) ) {
		// The original allocates before checking the template. Do not
		// leave an empty native entity behind on unsuccessful attempts.
		return false;
	}
	const char	 *definition = source->spawnArgs.GetString( "asteroid_def" );
	const idDict *args		 = gameLocal.FindEntityDefDict( definition, false );
	if ( !args || idStr::Icmp( args->GetString( "spawnclass" ), "jkxPeriodicMover" ) ) {
		return false;
	}
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	const idVec3 mins	= origin + spawnArgs.GetVector( "mins" );
	const idVec3 maxs	= origin + spawnArgs.GetVector( "maxs" );
	idVec3		 start;
	idVec3		 end;
	// OpenJK asteroid_field_think samples opposite faces without a clearance trace.
	// Resolve obstructions during the move rather than rerolling the path.
	const int cap = jk2::RandomInteger( gameLocal.random, 3 );
	for ( int i = 0; i < 3; ++i ) {
		if ( i == cap ) {
			const bool forward = jk2::RandomInteger( gameLocal.random, 2 ) != 0;
			start[ i ]		   = forward ? mins[ i ] : maxs[ i ];
			end[ i ]		   = forward ? maxs[ i ] : mins[ i ];
		} else {
			start[ i ] = jkx::AsteroidCoordinate( mins[ i ], maxs[ i ], jk2::RandomFloat( gameLocal.random, 0, 1 ) );
			end[ i ]   = jkx::AsteroidCoordinate( mins[ i ], maxs[ i ], jk2::RandomFloat( gameLocal.random, 0, 1 ) );
		}
	}
	const int duration =
		jkx::AsteroidDuration( ( end - start ).Length( ) / speed, idMath::INT_MAX - Max( gameLocal.time, 0 ) );
	if ( duration <= 0 ) {
		return false;
	}
	idDict launch;
	launch.SetInt( "instance", GetInstance( ) );
	launch.SetInt( "asteroid_owner", gameLocal.GetSpawnId( this ) );
	launch.SetVector( "origin", start );
	// Copy the remaining health of the selected brush, including prior hits.
	launch.SetInt( "health", source->health );
	launch.Set( "source_classname", "func_rotating" );
	idEntity *child = gameLocal.SpawnEntityDef( definition, &launch );
	if ( !child ) {
		return false;
	}
	idAngles angles;
	idAngles spin;
	for ( int i = 0; i < 3; ++i ) {
		angles[ i ] = jk2::RandomFloat( gameLocal.random, -360, 360 );
	}
	for ( int i = 0; i < 3; ++i ) {
		spin[ i ] = jk2::RandomFloat( gameLocal.random, -100, 100 );
	}
	static_cast<jkxPeriodicMover *>( child )->LaunchAsteroid( start, end, duration, angles, spin );
	return true;
}

void jkxAsteroidField::Event_Populate( ) {
	if ( !gameLocal.isServer || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ) {
		return;
	}
	const int  count	= spawnArgs.GetInt( "count" );
	const int  live		= CountAsteroids( );
	const bool launched = jkx::AsteroidNeeded( live, count ) && SpawnAsteroid( );
	PostEventMS( &EV_AsteroidPopulate, jkx::AsteroidInterval( live, count, launched ) );
}
