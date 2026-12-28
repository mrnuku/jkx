// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "Replicator.h"
#include "BreakablePolicy.h"

static const idEventDef EV_ReplicatorFinish( "<replicatorFinish>" );

CLASS_DECLARATION( idEntity, jkxReplicator )
EVENT( EV_Activate, jkxReplicator::Event_Activate )
EVENT( EV_ReplicatorFinish, jkxReplicator::Event_FinishSpawn )
END_CLASS

void jkxReplicator::Spawn( ) {
	Hide( );
	if ( gameLocal.isMultiplayer || GetGameTitle( ) == jkx::TITLE_UNSET || !*spawnArgs.GetString( "model_choice1" ) ) {
		PostEventMS( &EV_Remove, 0 );
	}
}

void jkxReplicator::Event_Activate( idEntity *activator ) {
	if ( gameLocal.isMultiplayer || GetGameTitle( ) == jkx::TITLE_UNSET || IsUseInactive( ) ) {
		return;
	}
	if ( IsHidden( ) ) {
		// Both Raven campaigns stop at the first missing model slot.
		int count = 0;
		while ( count < 6 && *spawnArgs.GetString( va( "model_choice%d", count + 1 ) ) ) {
			++count;
		}
		if ( count ) {
			SetModel( spawnArgs.GetString( va( "model_choice%d", gameLocal.random.RandomInt( count ) + 1 ) ) );
			Show( );
			PostEventMS( &EV_ReplicatorFinish, 4000 );
		}
		return;
	}
	if ( !spawnArgs.GetBool( "ready" ) ) {
		return;
	}
	spawnArgs.SetBool( "ready", false );
	Hide( );
	if ( activator && activator->IsType( idActor::Type ) ) {
		const int maximum = activator->IsType( idPlayer::Type )
								? static_cast<idPlayer *>( activator )->inventory.maxHealth
								: activator->spawnArgs.GetInt( "health", "100" );
		activator->health = jkx::ReplicatorHealth( activator->health, maximum );
	}
}

void jkxReplicator::Event_FinishSpawn( ) {
	spawnArgs.SetBool( "ready", true );
}
