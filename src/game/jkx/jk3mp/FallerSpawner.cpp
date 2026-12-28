// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../OutcastRandom.h"
#include "FallerSpawner.h"

static const idEventDef EV_FallerCreate( "<fallerCreate>" );

CLASS_DECLARATION( idEntity, jkxFallerSpawner )
EVENT( EV_Activate, jkxFallerSpawner::Event_Use )
EVENT( EV_FallerCreate, jkxFallerSpawner::Event_Create )
END_CLASS

void jkxFallerSpawner::Spawn( ) {
	GetPhysics( )->SetContents( 0 );
	if ( gameLocal.isServer && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP &&
		 !spawnArgs.GetString( "source_targetname" )[ 0 ] ) {
		Schedule( );
	}
}

void jkxFallerSpawner::Schedule( ) {
	const int interval = spawnArgs.GetInt( "interval", "500" );
	const int fudge	   = idMath::ClampInt( 0, 32767, spawnArgs.GetInt( "fudgefactor" ) );
	const int jitter   = jk2::RandomInteger( gameLocal.random, fudge + 1 );
	// A zero nextthink delay still waits for the next game frame. Never
	// recursively service a zero-delay native event in the same frame.
	const int maximum = idMath::INT_MAX - Max( gameLocal.time, 0 ) - jitter;
	PostEventMS( &EV_FallerCreate, idMath::ClampInt( 1, maximum, interval ) + jitter );
}

void jkxFallerSpawner::Event_Create( ) {
	idDict args;
	args.SetVector( "origin", GetPhysics( )->GetOrigin( ) );
	args.SetInt( "instance", GetInstance( ) );
	idEntity *child = gameLocal.SpawnEntityDef( spawnArgs.GetString( "def_faller" ), &args );
	if ( child && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_FALLER source=%d named=%d child=%d time=%d\n", entityNumber,
						  int( spawnArgs.GetString( "source_targetname" )[ 0 ] != '\0' ), child->entityNumber,
						  gameLocal.time );
	}
	if ( !spawnArgs.GetString( "source_targetname" )[ 0 ] ) {
		Schedule( );
	}
}

void jkxFallerSpawner::Event_Use( idEntity *activator ) {
	if ( gameLocal.isServer && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP &&
		 spawnArgs.GetString( "source_targetname" )[ 0 ] ) {
		Event_Create( );
	}
}
