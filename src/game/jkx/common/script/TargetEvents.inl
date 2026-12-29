// Copyright (C) 2026 JKX
#include "../../ai/Jedi.h"
#include "../../ai/PortableSentry.h"
#include "../../weapon/DeployedCharge.h"
#include "../../weapon/ThermalProjectile.h"
#include "../../sp/weapon/TripMine.h"
#include "TargetName.h"
#include "../../sp/ai/Seeker.h"

void idEntity::Event_UseNamedTarget( const char *target, const char *source ) {
	if ( !ScriptReceiver( *this ) || !target || !*target ) {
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

// G_Find scans targetname, not the ICARUS association table. KILL stops
// at the first match; REMOVE continues through the remaining entities.
static idEntity *NextScriptVictim( idEntity &owner, const char *target, int &index ) {
	if ( !idStr::Icmp( target, "self" ) || !idStr::Icmp( target, "enemy" ) ) {
		if ( index != 0 ) {
			return NULL;
		}
		index = ENTITYNUM_MAX_NORMAL;
		if ( !idStr::Icmp( target, "self" ) ) {
			return &owner;
		}
		return ScriptEnemy( owner );
	}
	while ( index < ENTITYNUM_MAX_NORMAL ) {
		idEntity *entity = gameLocal.entities[ index++ ];
		if ( !entity || entity->GetInstance( ) != owner.GetInstance( ) ) {
			continue;
		}
		if ( !idStr::Icmp( jkx::ScriptTargetName( *entity ), target ) ) {
			return entity;
		}
	}
	return NULL;
}

void idEntity::Event_RemoveNamedTarget( const char *target, const char *source ) {
	if ( !ScriptReceiver( *this ) || !target || !*target ) {
		return;
	}
	bool matched = false;
	int	 index	 = 0;
	while ( idEntity *entity = NextScriptVictim( *this, target, index ) ) {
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
		if ( entity->IsType( jkxEffectRunner::Type ) ) {
			static_cast<jkxEffectRunner *>( entity )->Retire( );
		}
		// Old saves still contain func_fx entities with queued fuel pulse events.
		rvEffect *fuel = ( entity->IsType( rvEffect::Type ) ? static_cast<rvEffect *>( entity ) : NULL );
		if ( fuel != NULL && fuel->spawnArgs.GetBool( "fuel_pulse" ) ) {
			fuel->RetireFuelPulses( );
		}
		idTrigger_Hurt *hazard =
			( entity->IsType( idTrigger_Hurt::Type ) ? static_cast<idTrigger_Hurt *>( entity ) : NULL );
		if ( hazard != NULL && hazard->spawnArgs.GetBool( "walkway_hurt" ) ) {
			hazard->Disable( );
		}
		const bool vehicle = entity->IsType( rvVehicle::Type );
		if ( vehicle && GetGameTitle( ) == jkx::GAME_JK3 ) {
			static_cast<rvVehicle *>( entity )->EjectAllDrivers( true );
		}
		// In the arena even NPCs stay visible until the 100 ms free.
		// Campaign clients disappear immediately without running death logic.
		const bool disappear = !gameLocal.isMultiplayer &&
							   ( vehicle || entity->IsType( idActor::Type ) || entity->IsType( jkxSeeker::Type ) );
		if ( disappear ) {
			if ( entity->IsType( jkxJedi::Type ) ) {
				static_cast<jkxJedi *>( entity )->RemoveScriptSaber( );
			}
			entity->Hide( );
			entity->GetPhysics( )->SetContents( 0 );
			entity->health		  = 0;
			entity->fl.takedamage = false;
			entity->spawnArgs.Delete( "source_targetname" );
			entity->BecomeInactive( TH_THINK | TH_PHYSICS );
		} else if ( gameLocal.isMultiplayer && entity->IsType( jkxNPC::Type ) ) {
			static_cast<jkxNPC *>( entity )->StopForRemovalJK3MP( );
		}
		entity->CancelEvents( &EV_Remove );
		entity->PostEventMS( &EV_Remove, disappear ? 500 : 100 );
	}
	if ( !matched ) {
		gameLocal.Warning( "JKX_SOURCE_REMOVE_EMPTY %s: '%s' on '%s'", source, target, GetName( ) );
	}
}

void idEntity::Event_Kill( const char *target, const char *source ) {
	if ( !ScriptReceiver( *this ) || !target || !*target ) {
		return;
	}
	int		  index	 = 0;
	idEntity *victim = NextScriptVictim( *this, target, index );
	if ( victim == NULL || victim == gameLocal.world ) {
		gameLocal.Warning( "JKX_SOURCE_KILL_EMPTY %s: '%s' on '%s'", source, target, GetName( ) );
		return;
	}
	const int previousHealth = victim->health;
	// Both SP Q3_Kill paths call the death function even for an
	// invincible func_breakable with no authored health. An explicit
	// KILL still owns that first death, independently of weapon damage.
	const bool liveBrush = !gameLocal.isMultiplayer && victim->IsType( jkxBreakableBrush::Type ) &&
						   !victim->spawnArgs.GetBool( "broken" ) && !victim->spawnArgs.GetBool( "authored_kill" );
	if ( previousHealth <= 0 && !liveBrush ) {
		return;
	}
	victim->spawnArgs.SetBool( "authored_kill", true );
	victim->health = 0;
	if ( victim->IsType( idActor::Type ) ) {
		victim->fl.noknockback = true;
		// Q3_Kill invokes the death callback directly with MOD_UNKNOWN.
		// Use the original held weapon before Killed clears the actor pose.
		if ( !gameLocal.isMultiplayer && ( victim->IsType( idPlayer::Type ) || victim->IsType( jkxNPC::Type ) ) ) {
			jkx::TossClientItems( *static_cast<idActor *>( victim ), NULL, jkx::HL_NONE, "" );
		}
	}
	// Academy server callbacks use suicide attribution. SP supplies no
	// attacker and keeps the running script alive through a self-kill.
	idEntity *credit = gameLocal.isMultiplayer ? victim : NULL;
	victim->Killed( credit, credit, previousHealth, vec3_zero, INVALID_JOINT );
}

void idEntity::Event_CleanDamagingEnts( ) {
	if ( !ScriptReceiver( *this ) || gameLocal.isMultiplayer ) {
		return;
	}
	const idPlayer *player = gameLocal.GetLocalPlayer( );
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *entity = gameLocal.entities[ i ];
		if ( !entity || entity->GetInstance( ) != GetInstance( ) ) {
			continue;
		}
		// Match live explosives, never their pickup items or wielders. A
		// map sentry without a player activator must survive the cleanup.
		if ( entity->IsType( jkxDeployedCharge::Type ) || entity->IsType( jkxThermalProjectile::Type ) ||
			 entity->IsType( jkxTripMine::Type ) ||
			 ( player && entity->IsType( jkxPortableSentry::Type ) &&
			   static_cast<jkxPortableSentry *>( entity )->Owner( ) == player ) ) {
			entity->CancelEvents( NULL );
			entity->BecomeInactive( TH_THINK | TH_PHYSICS );
			entity->Hide( );
			entity->GetPhysics( )->SetContents( 0 );
			entity->PostEventMS( &EV_Remove, 0 );
		} else if ( entity->IsType( jkxSeeker::Type ) ||
					( entity->IsType( jkxNPC::Type ) &&
					  !idStr::Icmp( entity->spawnArgs.GetString( "npc_class" ), "seeker" ) ) ) {
			// Raven treats a Seeker like a drone that has spent its ammo.
			entity->Damage( entity, entity, vec3_origin, "damage_script", 999.0f, INVALID_JOINT );
		}
	}
}
