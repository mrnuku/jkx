#include "../../entity/TargetActions.h"

void idEntity::Event_UseNamedTarget( const char *target, const char *source ) {
	if ( !gameLocal.world || !jkx::TargetScriptAuthority( gameLocal.GameVariant( ), gameLocal.isClient ) ||
		 ( gameLocal.isMultiplayer && GetGameTitle( ) != jkx::GAME_JK3 ) || !target || !*target ) {
		return;
	}
	// Academy's script USE is an exit request while the player drives the
	// legacy AT-ST, regardless of the supplied nonempty target name.
	if ( !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && this == gameLocal.GetLocalPlayer( ) ) {
		idPlayer		*player = static_cast<idPlayer *>( this );
		const rvVehicle *ride	= player->GetVehicleController( ).GetVehicle( );
		if ( ride && ride->spawnArgs.GetBool( "legacy_walker" ) ) {
			player->ExitVehicle( false );
			return;
		}
	}
	ActivateNamedTargets( target, source, this );
}

void idEntity::Event_RemoveNamedTarget( const char *target, const char *source ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || gameLocal.gameTitle == jkx::TITLE_UNSET ) {
		gameLocal.Error( "JKX authored REMOVE requires JK2 single-player" );
		return;
	}
	const bool self	   = idStr::Icmp( target, "self" ) == 0;
	bool	   matched = false;
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *entity = gameLocal.entities[ i ];
		if ( entity == NULL ||
			 ( self ? entity != this
					: target[ 0 ] == '\0' ||
						  idStr::Icmp( target, entity->spawnArgs.GetString( "source_targetname" ) ) != 0 ) ) {
			continue;
		}
		if ( entity == gameLocal.world || entity->IsType( idPlayer::Type ) ) {
			gameLocal.Warning( "JKX_SOURCE_REMOVE_PROTECTED %s: '%s'", source, entity->GetName( ) );
			continue;
		}
		matched = true;
		idFuncAASObstacle *obstacle =
			( entity->IsType( idFuncAASObstacle::Type ) ? static_cast<idFuncAASObstacle *>( entity ) : NULL );
		if ( obstacle != NULL ) {
			obstacle->SetState( false );
		}
		rvEffect *fuel = ( entity->IsType( rvEffect::Type ) ? static_cast<rvEffect *>( entity ) : NULL );
		if ( fuel != NULL && fuel->spawnArgs.GetBool( "fuel_pulse" ) ) {
			fuel->RetireFuelPulses( );
		}
		idTrigger_Hurt *hazard =
			( entity->IsType( idTrigger_Hurt::Type ) ? static_cast<idTrigger_Hurt *>( entity ) : NULL );
		if ( hazard != NULL && hazard->spawnArgs.GetBool( "walkway_hurt" ) ) {
			hazard->Disable( );
		}
		const bool actor = entity->IsType( idActor::Type );
		if ( actor ) {
			entity->Hide( );
			entity->GetPhysics( )->SetContents( 0 );
		}
		entity->PostEventMS( &EV_Remove, actor ? 500 : 100 );
	}
	if ( !matched ) {
		gameLocal.Warning( "JKX_SOURCE_REMOVE_EMPTY %s: '%s' on '%s'", source, target, GetName( ) );
	}
}

void idEntity::Event_Kill( const char *target, const char *source ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || gameLocal.gameTitle == jkx::TITLE_UNSET ) {
		gameLocal.Error( "JKX authored KILL requires JK2 single-player" );
		return;
	}
	idEntity *victim = NULL;
	if ( idStr::Icmp( target, "self" ) == 0 ) {
		victim = this;
	} else if ( idStr::Icmp( target, "enemy" ) == 0 ) {
		const idAI *actor = IsType( idAI::Type ) ? static_cast<const idAI *>( this ) : NULL;
		if ( actor != NULL ) {
			victim = actor->GetEnemy( );
		}
	} else if ( target[ 0 ] != '\0' ) {
		for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
			idEntity *entity = gameLocal.entities[ i ];
			if ( entity != NULL &&
				 ( idStr::Icmp( target, entity->spawnArgs.GetString( "source_targetname" ) ) == 0 ||
				   ( entity->IsType( idActor::Type ) &&
					 idStr::Icmp( target, entity->spawnArgs.GetString( "source_script_targetname" ) ) == 0 ) ) ) {
				victim = entity;
				break;
			}
		}
	}
	if ( victim == NULL || victim == gameLocal.world ) {
		gameLocal.Warning( "JKX_SOURCE_KILL_EMPTY %s: '%s' on '%s'", source, target, GetName( ) );
		return;
	}
	const int previousHealth = victim->health;
	if ( previousHealth <= 0 ) {
		return;
	}
	victim->spawnArgs.SetBool( "authored_kill", true );
	victim->health = 0;
	if ( victim->IsType( idActor::Type ) ) {
		victim->fl.noknockback = true;
		// Q3_Kill invokes the death callback directly with MOD_UNKNOWN.
		// Use the original held weapon before Killed clears the actor pose.
		if ( victim->IsType( idPlayer::Type ) || victim->IsType( jkxNPC::Type ) ) {
			jkx::TossClientItems( *static_cast<idActor *>( victim ), NULL, jkx::HL_NONE, "" );
		}
	}
	victim->Killed( NULL, NULL, previousHealth, vec3_zero, INVALID_JOINT );
}
