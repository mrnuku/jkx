/*

Invisible entities that affect other entities or the world when activated.

*/




#include "Game_local.h"
#include "../framework/GameDirPolicy.h"
#include "Projectile.h"
#include "vehicle/VehicleStatic.h"

/*
===============================================================================

idTarget

===============================================================================
*/

CLASS_DECLARATION( idEntity, idTarget )
END_CLASS

const idEventDef EV_JKXRunnerExecute( "<jkxRunnerExecute>", "E" );
const idEventDef EV_JKXSetUseScript( "jkxSetUseScript", "f", 'f' );
const idEventDef EV_JKXRelayExecute( "<jkxRelayExecute>", "E" );

const function_t *FindJKXTargetScript( const char *name, const idEntity &target ) {
	const function_t *function = gameLocal.program.FindFunction( name );
	if ( function == NULL || function->eventdef != NULL || function->type->ReturnType( ) != &type_void ||
		 function->type->NumParameters( ) != 1 || function->type->GetParmType( 0 ) != &type_entity ) {
		gameLocal.Warning( "JKX target '%s' cannot call '%s' as void(entity)", target.GetName( ), name );
		return NULL;
	}
	return function;
}

idThread *StartJKXTargetScript( const function_t *function, idEntity *owner, const char *name,
								const idEntity &target ) {
	idThread *thread = new idThread;
	thread->ClearStack( );
	thread->PushEntity( owner );
	thread->CallFunction( function, false );
	if ( owner != NULL && owner->IsType( idAI::Type ) ) {
		thread->SetJKXActorOwner( gameLocal.GetSpawnId( owner ), false );
		const bool	patrol	 = target.IsType( idTarget_JKXCinematicSpawner::Type ) &&
							   target.spawnArgs.GetBool( "jkx_combat_spawn" ) &&
							   target.spawnArgs.GetBool( "jkx_spawn_patrol" );
		const char *category = patrol ? "jkx-patrol" : "jkx-actor";
		thread->SetThreadName( va( "%s:%d:%s:%s", category, gameLocal.GetSpawnId( owner ), target.GetName( ), name ) );
	} else {
		thread->SetThreadName( va( "jkx:%s:%s", target.GetName( ), name ) );
	}
	thread->DelayedStart( 0 );
	return thread;
}

CLASS_DECLARATION( idTarget, idTarget_JKXCinematicSpawner )
EVENT( EV_Activate, idTarget_JKXCinematicSpawner::Event_Activate )
END_CLASS

static bool JKXTargetExcludedOnSkill( const idDict &args ) {
	// Raven's three difficulty categories map the native harder settings to Hard.
	const int skill = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	return ( args.GetInt( "jkx_spawn_excluded_skills" ) & ( 1 << skill ) ) != 0;
}

void idTarget_JKXCinematicSpawner::Spawn( ) {
	spawned = false;
	if ( spawnArgs.GetBool( "jkx_combat_spawn" ) && JKXTargetExcludedOnSkill( spawnArgs ) ) {
		spawnArgs.Delete( "jkx_source_targetname" );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	if ( spawnArgs.GetBool( "jkx_combat_spawn" ) && spawnArgs.GetBool( "jkx_spawn_on_start" ) ) {
		PostEventMS( &EV_Activate, 50, this );
	}
}

void idTarget_JKXCinematicSpawner::Save( idSaveGame *savefile ) const {
	savefile->WriteBool( spawned );
}

void idTarget_JKXCinematicSpawner::Restore( idRestoreGame *savefile ) {
	savefile->ReadBool( spawned );
}

void idTarget_JKXCinematicSpawner::Event_Activate( idEntity *activator ) {
	if ( spawned || gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		return;
	}
	const char *actorDef = spawnArgs.GetString( "def_jkx_spawn_actor" );
	const char *alias	 = spawnArgs.GetString( "jkx_spawn_actor_alias" );
	const char *callback = spawnArgs.GetString( "jkx_spawn_function" );
	const bool	combatSpawn = spawnArgs.GetBool( "jkx_combat_spawn" );
	if ( actorDef[ 0 ] == '\0' || ( !combatSpawn && alias[ 0 ] == '\0' ) ) {
		gameLocal.Warning( "JKX actor spawner '%s' lacks an actor definition or required alias", GetName( ) );
		return;
	}
	if ( spawnArgs.GetBool( "jkx_spawn_patrol" ) && ( !combatSpawn || callback[ 0 ] == '\0' ) ) {
		gameLocal.Warning( "JKX patrol spawner '%s' requires a combat actor callback", GetName( ) );
		return;
	}
	const function_t *function = NULL;
	if ( callback[ 0 ] != '\0' ) {
		function = FindJKXTargetScript( callback, *this );
		if ( function == NULL ) {
			return;
		}
	}
	idDict args;
	args.Set( "classname", actorDef );
	if ( combatSpawn ) {
		args.Set( "name", va( "%s_actor", GetName( ) ) );
		args.Set( "q3_source_entity", spawnArgs.GetString( "q3_source_entity" ) );
		const idKeyValue *deathTarget = spawnArgs.FindKey( "jkx_source_death_target" );
		if ( deathTarget != NULL ) {
			args.Set( "jkx_source_death_target", deathTarget->GetValue( ) );
		}
	}
	if ( alias[ 0 ] != '\0' ) {
		args.Set( "jkx_source_script_targetname", alias );
		args.Set( "jkx_source_targetname", alias );
	}
	if ( !combatSpawn && alias[ 0 ] == '\0' ) {
		args.Set( "jkx_source_targetname", spawnArgs.GetString( "jkx_source_targetname" ) );
	}
	for ( int slot = 1; slot <= 16; ++slot ) {
		char key[ 24 ];
		idStr::snPrintf( key, sizeof( key ), "jkx_source_parm%d", slot );
		const idKeyValue *parameter = spawnArgs.FindKey( key );
		if ( parameter != NULL ) {
			args.Set( key, parameter->GetValue( ) );
		}
	}
	const char *useFunction = spawnArgs.GetString( "jkx_actor_use_function" );
	if ( useFunction[ 0 ] != '\0' ) {
		args.Set( "jkx_actor_use_function", useFunction );
	}
	const char *painFunction = spawnArgs.GetString( "jkx_actor_pain_function" );
	if ( painFunction[ 0 ] != '\0' ) {
		args.Set( "jkx_actor_pain_function", painFunction );
	}
	const char *angerFunction = spawnArgs.GetString( "jkx_anger_function" );
	if ( angerFunction[ 0 ] != '\0' ) {
		args.Set( "jkx_anger_function", angerFunction );
	}
	const char *deathFunction = spawnArgs.GetString( "jkx_death_function" );
	if ( deathFunction[ 0 ] != '\0' ) {
		args.Set( "jkx_death_function", deathFunction );
	}
	args.SetVector( "origin", GetPhysics( )->GetOrigin( ) );
	args.SetFloat( "angle", spawnArgs.GetFloat( "angle" ) );
	idEntity *actor = NULL;
	if ( !gameLocal.SpawnEntityDef( args, &actor ) || actor == NULL || !actor->IsType( idAI::Type ) ) {
		gameLocal.Warning( "JKX actor spawner '%s' cannot spawn '%s'", GetName( ), actorDef );
		if ( actor != NULL ) {
			actor->PostEventMS( &EV_Remove, 0 );
		}
		return;
	}
	spawned = true;
	// A one-shot spawner retires its dispatch alias. Cinematic actors inherit it above.
	spawnArgs.Delete( "jkx_source_targetname" );
	if ( function != NULL ) {
		StartJKXTargetScript( function, actor, callback, *this );
	}
}

CLASS_DECLARATION( idTarget, idTarget_JKXRelay )
EVENT( EV_Activate, idTarget_JKXRelay::Event_Activate )
EVENT( EV_JKXRelayExecute, idTarget_JKXRelay::Event_Relay )
END_CLASS

void idTarget_JKXRelay::Spawn( ) {
	nextUse = 0;
	firing	= false;
}

void idTarget_JKXRelay::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( nextUse );
}

void idTarget_JKXRelay::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( nextUse );
	firing = false;
}

void idTarget_JKXRelay::Event_Activate( idEntity *activator ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		return;
	}
	if ( firing || nextUse < 0 || gameLocal.time < nextUse || spawnArgs.GetBool( "jkx_inactive" ) ) {
		return;
	}
	if ( spawnArgs.FindKey( "jkx_counter_remaining" ) != NULL ) {
		const int remaining = spawnArgs.GetInt( "jkx_counter_remaining" );
		if ( remaining <= 0 ) {
			return;
		}
		spawnArgs.SetInt( "jkx_counter_remaining", remaining - 1 );
		if ( remaining == 1 ) {
			nextUse = -1;
		}
		Event_Relay( activator );
		return;
	}
	const float delay = spawnArgs.GetFloat( "delay" );
	const float wait  = spawnArgs.GetFloat( "wait" );
	if ( !( delay >= 0 && delay <= 600 && wait >= -600 && wait <= 600 ) ) {
		gameLocal.Warning( "JKX relay '%s' has invalid timing", GetName( ) );
		return;
	}
	if ( delay > 0 ) {
		CancelEvents( &EV_JKXRelayExecute );
		PostEventMS( &EV_JKXRelayExecute, SEC2MS( delay ), activator );
		return;
	}
	nextUse = wait < 0 ? -1 : gameLocal.time + SEC2MS( wait );
	Event_Relay( activator );
}

void idTarget_JKXRelay::Event_Relay( idEntity *activator ) {
	if ( spawnArgs.GetBool( "jkx_checkpoint" ) ) {
		cmdSystem->BufferCommandText( CMD_EXEC_INSERT, "saveGame checkPoint\n" );
		return;
	}
	const idKeyValue *active = spawnArgs.FindKey( "jkx_set_active" );
	if ( active != NULL ) {
		const char *target	= spawnArgs.GetString( "jkx_source_target" );
		bool		matched = false;
		for ( int i = 0; i < ENTITYNUM_MAX_NORMAL && target[ 0 ] != '\0'; ++i ) {
			idEntity *entity = gameLocal.entities[ i ];
			if ( entity == NULL || idStr::Icmp( target, entity->spawnArgs.GetString( "jkx_source_targetname" ) ) != 0 ||
				 ( !entity->IsType( idTarget_JKXRelay::Type ) && !entity->IsType( idTarget_JKXScriptRunner::Type ) &&
				   !entity->IsType( rvJKXEmplaced::Type ) &&
				   !( entity->IsType( idTrigger_Hurt::Type ) && entity->spawnArgs.GetBool( "jkx_coolant_hurt" ) ) &&
				   !( entity->IsType( idTrigger_Multi::Type ) &&
					  entity->spawnArgs.GetBool( "jkx_brush_trigger" ) ) ) ) {
				continue;
			}
			const bool powered = spawnArgs.GetBool( "jkx_set_active" );
			if ( entity->IsType( rvJKXEmplaced::Type ) ) {
				static_cast<rvJKXEmplaced *>( entity )->SetJKXPowered( powered );
			} else {
				entity->spawnArgs.SetBool( "jkx_inactive", !powered );
			}
			matched = true;
		}
		if ( !matched ) {
			gameLocal.Warning( "JKX_SOURCE_ACTIVE_EMPTY %s: '%s'", GetName( ), target );
		}
		return;
	}
	idEntityPtr<idEntity> self( this );
	firing = true;
	const bool	intermediate = spawnArgs.GetInt( "jkx_counter_remaining" ) > 0;
	const char *target		 = spawnArgs.GetString( intermediate ? "jkx_counter_target2" : "jkx_source_target" );
	const char *callback	 = spawnArgs.GetString( "jkx_function" );
	if ( !intermediate && callback[ 0 ] != '\0' ) {
		const function_t *function = FindJKXTargetScript( callback, *this );
		if ( function != NULL ) {
			StartJKXTargetScript( function, this, callback, *this );
		}
	}
	if ( target[ 0 ] != '\0' || ( !intermediate && callback[ 0 ] == '\0' ) ) {
		ActivateJKXNamedTargets( target, GetName( ), activator );
	}
	idEntity *relay = self.GetEntity( );
	if ( relay != NULL ) {
		static_cast<idTarget_JKXRelay *>( relay )->firing = false;
	}
}

CLASS_DECLARATION( idTarget, idTarget_JKXScriptRunner )
EVENT( EV_Activate, idTarget_JKXScriptRunner::Event_Activate )
EVENT( EV_JKXRunnerExecute, idTarget_JKXScriptRunner::Event_Run )
EVENT( EV_JKXSetUseScript, idTarget_JKXScriptRunner::Event_SetUseScript )
END_CLASS

void idTarget_JKXScriptRunner::Spawn( ) {
	remaining = spawnArgs.GetInt( "count", "1" );
	if ( remaining == 0 ) {
		remaining = 1;
	}
	nextUse = 0;
	pending = false;
	useScriptSelection = -1;
	if ( JKXTargetExcludedOnSkill( spawnArgs ) ) {
		spawnArgs.Delete( "jkx_source_targetname" );
		PostEventMS( &EV_Remove, 0 );
	}
}

void idTarget_JKXScriptRunner::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( remaining );
	savefile->WriteInt( nextUse );
	savefile->WriteBool( pending );
	savefile->WriteInt( useScriptSelection );
}

void idTarget_JKXScriptRunner::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( remaining );
	savefile->ReadInt( nextUse );
	savefile->ReadBool( pending );
	savefile->ReadInt( useScriptSelection );
}

void idTarget_JKXScriptRunner::Event_SetUseScript( float selection ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ||
		 !spawnArgs.GetBool( "jkx_allow_use_script_switch" ) || !( selection == 0.0f || selection == 1.0f ) ) {
		gameLocal.Warning( "JKX runner '%s' rejected use script selection %g", GetName( ), selection );
		idThread::ReturnInt( 0 );
		return;
	}
	if ( selection == 1.0f &&
		 FindJKXTargetScript( spawnArgs.GetString( "jkx_alternate_use_script" ), *this ) == NULL ) {
		idThread::ReturnInt( 0 );
		return;
	}
	useScriptSelection = int( selection );
	idThread::ReturnInt( 1 );
}

void idTarget_JKXScriptRunner::Event_Activate( idEntity *activator ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		return;
	}
	if ( pending || useScriptSelection == 0 || gameLocal.time < nextUse || remaining == 0 ||
		 spawnArgs.GetBool( "jkx_inactive" ) ) {
		return;
	}
	const float delay = spawnArgs.GetFloat( "delay" );
	if ( !( delay >= 0 && delay <= 600 ) ) {
		gameLocal.Warning( "JKX script runner '%s' has invalid delay", GetName( ) );
		return;
	}
	if ( delay == 0 ) {
		Event_Run( activator );
		return;
	}
	pending = true;
	PostEventMS( &EV_JKXRunnerExecute, SEC2MS( delay ), activator );
}

void idTarget_JKXScriptRunner::Event_Run( idEntity *activator ) {
	pending = false;
	if ( useScriptSelection == 0 ) {
		return;
	}
	const char *name = spawnArgs.GetString( useScriptSelection == 1 ? "jkx_alternate_use_script" : "jkx_function" );
	const function_t *function = FindJKXTargetScript( name, *this );
	if ( function == NULL ) {
		return;
	}
	idEntity   *owner = spawnArgs.GetBool( "jkx_run_on_activator" ) ? activator : this;
	const float wait  = spawnArgs.GetFloat( "wait" );
	if ( owner == NULL || !( wait >= 0 && wait <= 600 ) ) {
		gameLocal.Warning( "JKX script runner '%s' has no owner or has invalid wait", GetName( ) );
		return;
	}
	if ( remaining > 0 ) {
		--remaining;
	}
	nextUse			 = gameLocal.time + SEC2MS( wait );
	StartJKXTargetScript( function, owner, name, *this );
}


/*
===============================================================================

idTarget_Remove

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_Remove )
	EVENT( EV_Activate, idTarget_Remove::Event_Activate )
END_CLASS

/*
================
idTarget_Remove::Event_Activate
================
*/
void idTarget_Remove::Event_Activate( idEntity *activator ) {
	int			i;
	idEntity	*ent;

	for( i = 0; i < targets.Num(); i++ ) {
		ent = targets[ i ].GetEntity();
		if ( ent ) {
			ent->PostEventMS( &EV_Remove, 0 );
		}
	}

	// delete our self when done
	PostEventMS( &EV_Remove, 0 );
}


/*
===============================================================================

idTarget_Show

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_Show )
	EVENT( EV_Activate, idTarget_Show::Event_Activate )
END_CLASS

/*
================
idTarget_Show::Event_Activate
================
*/
void idTarget_Show::Event_Activate( idEntity *activator ) {
	int			i;
	idEntity	*ent;

	for( i = 0; i < targets.Num(); i++ ) {
		ent = targets[ i ].GetEntity();
		if ( ent ) {
			ent->Show();
		}
	}

	// delete our self when done
	PostEventMS( &EV_Remove, 0 );
}


/*
===============================================================================

idTarget_Damage

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_Damage )
	EVENT( EV_Activate, idTarget_Damage::Event_Activate )
END_CLASS

/*
================
idTarget_Damage::Event_Activate
================
*/
void idTarget_Damage::Event_Activate( idEntity *activator ) {
	int			i;
	const char *damage;
	idEntity *	ent;

	damage = spawnArgs.GetString( "def_damage", "damage_generic" );
	for( i = 0; i < targets.Num(); i++ ) {
		ent = targets[ i ].GetEntity();
		if ( ent ) {
			ent->Damage( this, this, vec3_origin, damage, 1.0f, INVALID_JOINT );
		}
	}
}


/*
===============================================================================

idTarget_SessionCommand

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_SessionCommand )
	EVENT( EV_Activate, idTarget_SessionCommand::Event_Activate )
END_CLASS

/*
================
idTarget_SessionCommand::Event_Activate
================
*/
void idTarget_SessionCommand::Event_Activate( idEntity *activator ) {
	gameLocal.sessionCommand = spawnArgs.GetString( "command" );
}


/*
===============================================================================

idTarget_EndLevel

Just a modified form of idTarget_SessionCommand
===============================================================================
*/

// One independent instance per source USE, as in Raven's moving FX trail.
static const idEventDef EV_JKXHallTrailTick( "<jkxHallTrailTick>", NULL );

class idJKXHallTrailPulse : public idEntity {
public:
	CLASS_PROTOTYPE( idJKXHallTrailPulse );

	void Start( idEntity *source, const idVec3 &origin, const idVec3 &heading );
	bool BelongsTo( const idEntity *source ) const;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	void Event_Tick( );
	void DamageAt( const idVec3 &position );

	idEntityPtr<idEntity> emitter;
	idVec3				  start		 = vec3_origin;
	idVec3				  direction	 = vec3_zero;
	idVec3				  previous	 = vec3_origin;
	int					  startTime	 = 0;
	int					  nextSample = 50;
};

class idTarget_JKXHallTrail : public idTarget {
public:
	CLASS_PROTOTYPE( idTarget_JKXHallTrail );

private:
	void Event_Activate( idEntity *activator );
};

CLASS_DECLARATION( idEntity, idJKXHallTrailPulse )
EVENT( EV_JKXHallTrailTick, idJKXHallTrailPulse::Event_Tick )
END_CLASS

CLASS_DECLARATION( idTarget, idTarget_JKXHallTrail )
EVENT( EV_Activate, idTarget_JKXHallTrail::Event_Activate )
END_CLASS

void idJKXHallTrailPulse::Start( idEntity *source, const idVec3 &origin, const idVec3 &heading ) {
	emitter	  = source;
	start	  = origin;
	previous  = origin;
	direction = heading;
	startTime = gameLocal.time;
	SetOrigin( origin );
	PostEventMS( &EV_JKXHallTrailTick, nextSample );
}

bool idJKXHallTrailPulse::BelongsTo( const idEntity *source ) const {
	return emitter.GetEntity( ) == source;
}

void idJKXHallTrailPulse::Save( idSaveGame *savefile ) const {
	emitter.Save( savefile );
	savefile->WriteVec3( start );
	savefile->WriteVec3( direction );
	savefile->WriteVec3( previous );
	savefile->WriteInt( startTime );
	savefile->WriteInt( nextSample );
}

void idJKXHallTrailPulse::Restore( idRestoreGame *savefile ) {
	emitter.Restore( savefile );
	savefile->ReadVec3( start );
	savefile->ReadVec3( direction );
	savefile->ReadVec3( previous );
	savefile->ReadInt( startTime );
	savefile->ReadInt( nextSample );
	// The native event queue restores the pending sample with the same map clock.
}

void idJKXHallTrailPulse::DamageAt( const idVec3 &position ) {
	constexpr float radius = 128.0f;
	idEntity	   *found[ MAX_GENTITIES ];
	const int		count =
		gameLocal.EntitiesTouchingBounds( this, idBounds( position ).Expand( radius ), MASK_ALL, found, MAX_GENTITIES );
	idStaticList<idEntityPtr<idEntity>, MAX_GENTITIES> victims;
	for ( int i = 0; i < count; ++i ) {
		idEntity *victim = found[ i ];
		if ( victim != NULL && victim != this && victim->CanTakeDamage( ) &&
			 victim->GetPhysics( )->GetContents( ) != 0 ) {
			*victims.Alloc( ) = victim;
		}
	}
	idEntityPtr<idJKXHallTrailPulse> self( this );
	for ( int i = 0; i < victims.Num( ); ++i ) {
		idEntity *victim = victims[ i ].GetEntity( );
		if ( victim == NULL ) {
			continue;
		}
		idVec3	  push;
		const int damage = gameLocal.JKXRadiusDamagePoints( position, this, *victim, radius, 128, push );
		if ( damage > 0 ) {
			// The travelling pulse owns damage attribution. The map emitter only owns the travel trace.
			victim->Damage( gameLocal.world, this, push, "jkx_damage_post_hall_trail", float( damage ), INVALID_JOINT );
			if ( self.GetEntity( ) == NULL ) {
				return;
			}
		}
	}
}

void idJKXHallTrailPulse::Event_Tick( ) {
	static const int interval	   = 50;
	static const int traceMask	   = MASK_SHOT_BOUNDINGBOX | CONTENTS_CORPSE | CONTENTS_PROJECTILECLIP;
	static const int maxTravelTime = 51200;
	const int		 elapsed	   = gameLocal.time - startTime;
	for ( int catchup = 0; catchup < 16 && nextSample <= elapsed; ++catchup ) {
		if ( nextSample > maxTravelTime ) {
			gameLocal.Warning( "JKX hall trail escaped without a shot-mask collision" );
			PostEventMS( &EV_Remove, 0 );
			return;
		}
		const idVec3 position = start + direction * ( float( nextSample ) * 0.35f );
		trace_t		 hit;
		gameLocal.TracePoint( this, hit, previous, position, traceMask, emitter.GetEntity( ) );
		if ( hit.fraction < 1.0f ) {
			PostEventMS( &EV_Remove, 0 );
			return;
		}
		previous = position;
		SetOrigin( position );
		idEntityPtr<idJKXHallTrailPulse> self( this );
		DamageAt( position );
		if ( self.GetEntity( ) == NULL ) {
			return;
		}
		if ( spawnArgs.GetString( "fx_trail_pulse" )[ 0 ] != '\0' ) {
			// Keep particles at this sample after the moving emitter reaches its next tick or hits a wall.
			gameLocal.PlayEffect( spawnArgs, "fx_trail_pulse", position, direction.ToMat3( ) );
		}
		nextSample += interval;
	}
	PostEventMS( &EV_JKXHallTrailTick, Max( 1, nextSample - elapsed ) );
}

void idTarget_JKXHallTrail::Event_Activate( idEntity *activator ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		return;
	}
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	idVec3		 aim;
	if ( !spawnArgs.GetVector( "jkx_trail_aim", NULL, aim ) ) {
		gameLocal.Warning( "JKX hall trail '%s' has no authored aim point", GetName( ) );
		return;
	}
	idVec3		direction = aim - origin;
	const float distance  = direction.Normalize( );
	if ( !( distance > 0.01f && distance < 65536.0f ) ) {
		gameLocal.Warning( "JKX hall trail '%s' has an invalid aim direction", GetName( ) );
		return;
	}
	int active = 0;
	for ( int i = 0; i < gameLocal.num_entities; ++i ) {
		const idEntity			  *entity = gameLocal.entities[ i ];
		const idJKXHallTrailPulse *pulse  = entity != NULL && entity->IsType( idJKXHallTrailPulse::Type )
												? static_cast<const idJKXHallTrailPulse *>( entity )
												: NULL;
		if ( pulse != NULL && pulse->BelongsTo( this ) ) {
			++active;
		}
	}
	if ( active >= 16 ) {
		gameLocal.Warning( "JKX hall trail '%s' exceeded 16 simultaneous instances", GetName( ) );
		return;
	}
	idDict args;
	args.Set( "classname", "jkx_post_hall_trail_pulse" );
	args.SetVector( "origin", origin );
	args.Set( "fx_trail_pulse", spawnArgs.GetString( "fx_trail_pulse" ) );
	idEntity *spawned = NULL;
	if ( !gameLocal.SpawnEntityDef( args, &spawned ) || spawned == NULL ||
		 !spawned->IsType( idJKXHallTrailPulse::Type ) ) {
		if ( spawned != NULL ) {
			spawned->PostEventMS( &EV_Remove, 0 );
		}
		gameLocal.Warning( "JKX hall trail '%s' could not spawn a native pulse", GetName( ) );
		return;
	}
	static_cast<idJKXHallTrailPulse *>( spawned )->Start( this, origin, direction );
}

CLASS_DECLARATION( idTarget, idTarget_EndLevel )
	EVENT( EV_Activate,		idTarget_EndLevel::Event_Activate )
END_CLASS

/*
================
idTarget_EndLevel::Event_Activate
================
*/
void idTarget_EndLevel::Event_Activate( idEntity *activator ) {
	idStr nextMap;

#ifdef ID_DEMO_BUILD
	if ( spawnArgs.GetBool( "endOfGame" ) ) {
		cvarSystem->SetCVarBool( "g_nightmare", true );
		gameLocal.sessionCommand = "endofDemo";
		return;
	}
#else
	if ( spawnArgs.GetBool( "endOfGame" ) ) {
		cvarSystem->SetCVarBool( "g_nightmare", true );
		gameLocal.sessionCommand = "endOfGame";
		return;
	}
#endif
	if ( !spawnArgs.GetString( "nextMap", "", nextMap ) ) {
		gameLocal.Printf( "idTarget_SessionCommand::Event_Activate: no nextMap key\n" );
		return;
	}

	if ( spawnArgs.GetBool( "jkx_campaign_boundary" ) ) {
		if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
			 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ||
			 idStr::Icmp( nextMap, "artus_mine" ) != 0 || activator == NULL ||
			 ( !activator->IsType( idPlayer::Type ) &&
			   ( !activator->IsType( idTarget_JKXScriptRunner::Type ) ||
				 idStr::Icmp( activator->spawnArgs.GetString( "jkx_source_script" ),
							  "scripts/cinematics/cinematic3.ibi" ) != 0 ) ) ) {
			return;
		}
		if ( !spawnArgs.GetBool( "jkx_campaign_boundary_reached" ) ) {
			spawnArgs.SetBool( "jkx_campaign_boundary_reached", true );
			gameLocal.Printf( "JKX_CAMPAIGN_BOUNDARY: Kejim Base complete. Artus Mine is outside this milestone.\n" );
		}
		return;
	}

	if ( spawnArgs.GetBool( "jkx_require_compiled_nextmap" ) ) {
		const char	prefix[] = "q3convert/";
		const idStr path	 = idStr( "maps/" ) + nextMap;
		if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
			 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 || !activator ||
			 !activator->IsType( idPlayer::Type ) || idStr::Cmpn( nextMap, prefix, sizeof( prefix ) - 1 ) != 0 ||
			 !idGameDirPolicy::IsPortableSegment( nextMap.c_str( ) + sizeof( prefix ) - 1 ) ||
			 fileSystem->ReadFile( path + ".map", NULL ) <= 0 || fileSystem->ReadFile( path + ".proc", NULL ) <= 0 ) {
			gameLocal.Warning( "JKX exit cannot enter the configured compiled map '%s'", nextMap.c_str( ) );
			return;
		}
	}

	if ( spawnArgs.GetInt( "devmap", "0" ) ) {
		gameLocal.sessionCommand = "devmap ";	// only for special demos
	} else {
		gameLocal.sessionCommand = "map ";
	}

	gameLocal.sessionCommand += nextMap;

// RAVEN BEGIN
// jscott: additional info for multiple maps
	const char* entityFilter;
	if( spawnArgs.GetString( "entityFilter", "", &entityFilter ) && *entityFilter ) {
		gameLocal.sessionCommand += " ";
		gameLocal.sessionCommand += entityFilter;
	}	
// RAVEN END
}


/*
===============================================================================

idTarget_WaitForButton

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_WaitForButton )
	EVENT( EV_Activate, idTarget_WaitForButton::Event_Activate )
END_CLASS

/*
================
idTarget_WaitForButton::Event_Activate
================
*/
void idTarget_WaitForButton::Event_Activate( idEntity *activator ) {
	if ( thinkFlags & TH_THINK ) {
		BecomeInactive( TH_THINK );
	} else {
		// always allow during cinematics
		cinematic = true;
		BecomeActive( TH_THINK );
	}
}

/*
================
idTarget_WaitForButton::Think
================
*/
void idTarget_WaitForButton::Think( void ) {
	idPlayer *player;

	if ( thinkFlags & TH_THINK ) {
		player = gameLocal.GetLocalPlayer();
		if ( player && !( player->oldButtons & BUTTON_ATTACK ) && ( player->usercmd.buttons & BUTTON_ATTACK ) ) {
			player->usercmd.buttons &= ~BUTTON_ATTACK;
			BecomeInactive( TH_THINK );
			ActivateTargets( player );
		}
	} else {
		BecomeInactive( TH_ALL );
	}
}


/*
===============================================================================

idTarget_SetGlobalShaderParm

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_SetGlobalShaderTime )
EVENT( EV_Activate,	idTarget_SetGlobalShaderTime::Event_Activate )
END_CLASS

/*
================
idTarget_SetGlobalShaderTime::Event_Activate
================
*/
void idTarget_SetGlobalShaderTime::Event_Activate( idEntity *activator ) {
	int parm = spawnArgs.GetInt( "globalParm" );
	float time = -MS2SEC( gameLocal.time );
	if ( parm >= 0 && parm < MAX_GLOBAL_SHADER_PARMS ) {
		gameLocal.globalShaderParms[parm] = time;
	}
}

/*
===============================================================================

idTarget_SetShaderParm

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_SetShaderParm )
	EVENT( EV_Activate,	idTarget_SetShaderParm::Event_Activate )
END_CLASS

/*
================
idTarget_SetShaderParm::Event_Activate
================
*/
void idTarget_SetShaderParm::Event_Activate( idEntity *activator ) {
	int			i;
	idEntity *	ent;
	float		value;
	idVec3		color;
	int			parmnum;

	// set the color on the targets
	if ( spawnArgs.GetVector( "_color", "1 1 1", color ) ) {
		for( i = 0; i < targets.Num(); i++ ) {
			ent = targets[ i ].GetEntity();
			if ( ent ) {
				ent->SetColor( color[ 0 ], color[ 1 ], color[ 2 ] );
			}
		}
	}

	// set any shader parms on the targets
	for( parmnum = 0; parmnum < MAX_ENTITY_SHADER_PARMS; parmnum++ ) {
		if ( spawnArgs.GetFloat( va( "shaderParm%d", parmnum ), "0", value ) ) {
			for( i = 0; i < targets.Num(); i++ ) {
				ent = targets[ i ].GetEntity();
				if ( ent ) {
					ent->SetShaderParm( parmnum, value );
				}
			}
			if (spawnArgs.GetBool("toggle") && (value == 0 || value == 1)) {
				int val = value;
				val ^= 1;
				value = val;
				spawnArgs.SetFloat(va("shaderParm%d", parmnum), value);
			}
		}
	}
}


/*
===============================================================================

idTarget_SetShaderTime

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_SetShaderTime )
	EVENT( EV_Activate,	idTarget_SetShaderTime::Event_Activate )
END_CLASS

/*
================
idTarget_SetShaderTime::Event_Activate
================
*/
void idTarget_SetShaderTime::Event_Activate( idEntity *activator ) {
	int			i;
	idEntity *	ent;
	float		time;

	time = -MS2SEC( gameLocal.time );
	for( i = 0; i < targets.Num(); i++ ) {
		ent = targets[ i ].GetEntity();
		if ( ent ) {
			ent->SetShaderParm( SHADERPARM_TIMEOFFSET, time );
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
			if ( ent->IsType( idLight::GetClassType() ) ) {
// RAVEN END
				static_cast<idLight *>(ent)->SetLightParm( SHADERPARM_TIMEOFFSET, time );
			}
		}
	}
}

/*
===============================================================================

idTarget_FadeEntity

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_FadeEntity )
	EVENT( EV_Activate,				idTarget_FadeEntity::Event_Activate )
END_CLASS

/*
================
idTarget_FadeEntity::idTarget_FadeEntity
================
*/
idTarget_FadeEntity::idTarget_FadeEntity( void ) {
	fadeFrom.Zero();
	fadeStart = 0;
	fadeEnd = 0;
}

/*
================
idTarget_FadeEntity::Save
================
*/
void idTarget_FadeEntity::Save( idSaveGame *savefile ) const {
	savefile->WriteVec4( fadeFrom );
	savefile->WriteInt( fadeStart );
	savefile->WriteInt( fadeEnd );
}

/*
================
idTarget_FadeEntity::Restore
================
*/
void idTarget_FadeEntity::Restore( idRestoreGame *savefile ) {
	savefile->ReadVec4( fadeFrom );
	savefile->ReadInt( fadeStart );
	savefile->ReadInt( fadeEnd );
}

/*
================
idTarget_FadeEntity::Event_Activate
================
*/
void idTarget_FadeEntity::Event_Activate( idEntity *activator ) {
	idEntity *ent;
	int i;

	if ( !targets.Num() ) {
		return;
	}

	// always allow during cinematics
	cinematic = true;
	BecomeActive( TH_THINK );

	ent = this;
	for( i = 0; i < targets.Num(); i++ ) {
		ent = targets[ i ].GetEntity();
		if ( ent ) {
			ent->GetColor( fadeFrom );
			break;
		}
	}

	fadeStart = gameLocal.time;
	fadeEnd = gameLocal.time + SEC2MS( spawnArgs.GetFloat( "fadetime" ) );
}

/*
================
idTarget_FadeEntity::Think
================
*/
void idTarget_FadeEntity::Think( void ) {
	int			i;
	idEntity	*ent;
	idVec4		color;
	idVec4		fadeTo;
	float		frac;

	if ( thinkFlags & TH_THINK ) {
		GetColor( fadeTo );
		if ( gameLocal.time >= fadeEnd ) {
			color = fadeTo;
			BecomeInactive( TH_THINK );
		} else {
			frac = ( float )( gameLocal.time - fadeStart ) / ( float )( fadeEnd - fadeStart );
			color.Lerp( fadeFrom, fadeTo, frac );
		}

		// set the color on the targets
		for( i = 0; i < targets.Num(); i++ ) {
			ent = targets[ i ].GetEntity();
			if ( ent ) {
				ent->SetColor( color );
			}
		}
	} else {
		BecomeInactive( TH_ALL );
	}
}

/*
===============================================================================

idTarget_LightFadeIn

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_LightFadeIn )
	EVENT( EV_Activate,				idTarget_LightFadeIn::Event_Activate )
END_CLASS

/*
================
idTarget_LightFadeIn::Event_Activate
================
*/
void idTarget_LightFadeIn::Event_Activate( idEntity *activator ) {
	idEntity *ent;
	idLight *light;
	int i;
	float time;

	if ( !targets.Num() ) {
		return;
	}

	time = spawnArgs.GetFloat( "fadetime" );
	ent = this;
	for( i = 0; i < targets.Num(); i++ ) {
		ent = targets[ i ].GetEntity();
		if ( !ent ) {
			continue;
		}
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
		if ( ent->IsType( idLight::GetClassType() ) ) {
// RAVEN END
			light = static_cast<idLight *>( ent );
			light->FadeIn( time );
		} else {
			gameLocal.Printf( "'%s' targets non-light '%s'", name.c_str(), ent->GetName() );
		}
	}
}

/*
===============================================================================

idTarget_LightFadeOut

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_LightFadeOut )
	EVENT( EV_Activate,				idTarget_LightFadeOut::Event_Activate )
END_CLASS

/*
================
idTarget_LightFadeOut::Event_Activate
================
*/
void idTarget_LightFadeOut::Event_Activate( idEntity *activator ) {
	idEntity *ent;
	idLight *light;
	int i;
	float time;

	if ( !targets.Num() ) {
		return;
	}

	time = spawnArgs.GetFloat( "fadetime" );
	ent = this;
	for( i = 0; i < targets.Num(); i++ ) {
		ent = targets[ i ].GetEntity();
		if ( !ent ) {
			continue;
		}
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
		if ( ent->IsType( idLight::GetClassType() ) ) {
// RAVEN END
			light = static_cast<idLight *>( ent );
			light->FadeOut( time );
		} else {
			gameLocal.Printf( "'%s' targets non-light '%s'", name.c_str(), ent->GetName() );
		}
	}
}

/*
===============================================================================

idTarget_Give

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_Give )
	EVENT( EV_Activate,				idTarget_Give::Event_Activate )
// RAVEN BEGIN
// abahr:
	EVENT( EV_PostSpawn,			idTarget_Give::Event_PostSpawn )
// RAVEN END
END_CLASS

/*
================
idTarget_Give::Spawn
================
*/
void idTarget_Give::Spawn( void ) {
// RAVEN BEGIN
// abahr: fixing issue with EV_Activate not taking NULL ptrs
	if ( spawnArgs.GetBool( "onSpawn" ) ) {
		PostEventMS( &EV_PostSpawn, 50 );

// mwhitlock: Dynamic memory consolidation
#if defined(_RV_MEM_SYS_SUPPORT)
		const idKeyValue *kv = spawnArgs.MatchPrefix( "item", NULL );
		while ( kv ) {
			const idDict *dict = gameLocal.FindEntityDefDict( kv->GetValue(), false );
			kv = spawnArgs.MatchPrefix( "item", kv );
		}
#endif
	}
// RAVEN END

	// precache decls
	const idKeyValue *kv = spawnArgs.MatchPrefix( "item", NULL );
	while ( kv ) {
		declManager->FindType( DECL_ENTITYDEF, kv->GetValue(), false, false );
		kv = spawnArgs.MatchPrefix( "item", kv );
	}
}

// RAVEN BEGIN
// abahr: fixing issue with EV_Activate not taking NULL ptrs
/*
================
idTarget_Give::Event_PostSpawn
================
*/
void idTarget_Give::Event_PostSpawn() {
	ProcessEvent( &EV_Activate, gameLocal.GetLocalPlayer() );
}
// RAVEN END

/*
================
idTarget_Give::Event_Activate
================
*/
void idTarget_Give::Event_Activate( idEntity *activator ) {
	
	if ( spawnArgs.GetBool( "development" ) && developer.GetInteger() == 0 ) {
		return;
	}

	static int giveNum = 0;
	idPlayer *player = gameLocal.GetLocalPlayer();
	if ( player ) {
		const bool quietStartupGive = spawnArgs.GetBool( "onSpawn" ) || player->IsApplyingStartupLoadout();
		const idKeyValue *kv = spawnArgs.MatchPrefix( "item", NULL );
		while ( kv ) {
			const idDict *dict = gameLocal.FindEntityDefDict( kv->GetValue(), false );
			if ( dict ) {
				idDict d2;
				d2.Copy( *dict );
				d2.Set( "name", va( "givenitem_%i", giveNum++ ) );
				idEntity *ent = NULL;
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
				if ( gameLocal.SpawnEntityDef( d2, &ent ) && ent && ent->IsType( idItem::GetClassType() ) ) {
// RAVEN END
					idItem *item = static_cast<idItem*>(ent);
					item->GiveToPlayer( player, !quietStartupGive );
					item->PostEventMS ( &EV_Remove, 0 );

					// rules are that if we are given a weapon by a character, we are supposed to switch to it regardless of
					//	whether auto-switch is on or not.
					if ( !quietStartupGive && !gameLocal.isMultiplayer && !player->GetUserInfo()->GetBool( "ui_autoSwitch" ) && !spawnArgs.GetBool( "onSpawn" )) {
						const idKeyValue *kv = ent->spawnArgs.FindKey( "weaponclass" );
						if ( kv ) {
							// does player already have this weapon selected?
							if ( player->weapon && idStr::Icmp(player->weapon->GetClassname(), kv->GetValue())) {
								kv = ent->spawnArgs.FindKey( "inv_weapon" );
								if ( kv ) {
									// nope, so attempt to switch to this weapon
									player->SelectWeapon(kv->GetValue());
								}
							}
						}
					}
				}
			}
			kv = spawnArgs.MatchPrefix( "item", kv );
		}
		if ( quietStartupGive && !player->IsApplyingStartupLoadout() ) {
			player->SetCurrentWeaponReady();
		}
	}
}

/*
===============================================================================

idTarget_GiveEmail

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_GiveEmail )
EVENT( EV_Activate,				idTarget_GiveEmail::Event_Activate )
END_CLASS

/*
================
idTarget_GiveEmail::Spawn
================
*/
void idTarget_GiveEmail::Spawn( void ) {
}

/*
================
idTarget_GiveEmail::Event_Activate
================
*/
void idTarget_GiveEmail::Event_Activate( idEntity *activator ) {
// RAVEN BEGIN
// bdube: not using email	
/*
	idPlayer *player = gameLocal.GetLocalPlayer();
	const idDeclPDA *pda = player->GetPDA();
	if ( pda ) {
		player->GiveEmail( spawnArgs.GetString( "email" ) );
	} else {
		player->ShowTip( spawnArgs.GetString( "text_infoTitle" ), spawnArgs.GetString( "text_PDANeeded" ), true );
	}
*/
// RAVEN END
}


/*
===============================================================================

idTarget_SetModel

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_SetModel )
	EVENT( EV_Activate,	idTarget_SetModel::Event_Activate )
END_CLASS

/*
================
idTarget_SetModel::Spawn
================
*/
void idTarget_SetModel::Spawn( void ) {
	const char *model;

	model = spawnArgs.GetString( "newmodel" );
	if ( declManager->FindType( DECL_MODELDEF, model, false ) == NULL ) {
		// precache the render model
		renderModelManager->FindModel( model );
		// precache .cm files only
		collisionModelManager->PreCacheModel( gameLocal.GetMapName(), model );
	}
}

/*
================
idTarget_SetModel::Event_Activate
================
*/
void idTarget_SetModel::Event_Activate( idEntity *activator ) {
	for( int i = 0; i < targets.Num(); i++ ) {
		idEntity *ent = targets[ i ].GetEntity();
		if ( ent ) {
			ent->SetModel( spawnArgs.GetString( "newmodel" ) );
		}
	}
}


/*
===============================================================================

idTarget_SetInfluence

===============================================================================
*/

const idEventDef EV_RestoreInfluence( "<RestoreInfluece>" );
const idEventDef EV_GatherEntities( "<GatherEntities>" );
const idEventDef EV_Flash( "<Flash>", "fd" );
const idEventDef EV_ClearFlash( "<ClearFlash>", "f" );

CLASS_DECLARATION( idTarget, idTarget_SetInfluence )
	EVENT( EV_Activate,	idTarget_SetInfluence::Event_Activate )
	EVENT( EV_RestoreInfluence,	idTarget_SetInfluence::Event_RestoreInfluence )
	EVENT( EV_GatherEntities, idTarget_SetInfluence::Event_GatherEntities )
	EVENT( EV_Flash, idTarget_SetInfluence::Event_Flash )
	EVENT( EV_ClearFlash, idTarget_SetInfluence::Event_ClearFlash )
END_CLASS

/*
================
idTarget_SetInfluence::idTarget_SetInfluence
================
*/
idTarget_SetInfluence::idTarget_SetInfluence( void ) {
	flashIn = 0.0f;
	flashOut = 0.0f;
	delay = 0.0f;
	switchToCamera = NULL;
	soundFaded = false;
	restoreOnTrigger = false;
}

/*
================
idTarget_SetInfluence::Save
================
*/
void idTarget_SetInfluence::Save( idSaveGame *savefile ) const {
	int i;

	savefile->WriteInt( lightList.Num() );
	for( i = 0; i < lightList.Num(); i++ ) {
		savefile->WriteInt( lightList[ i ] );
	}

	savefile->WriteInt( guiList.Num() );
	for( i = 0; i < guiList.Num(); i++ ) {
		savefile->WriteInt( guiList[ i ] );
	}

	savefile->WriteInt( soundList.Num() );
	for( i = 0; i < soundList.Num(); i++ ) {
		savefile->WriteInt( soundList[ i ] );
	}

	savefile->WriteInt( genericList.Num() );
	for( i = 0; i < genericList.Num(); i++ ) {
		savefile->WriteInt( genericList[ i ] );
	}

	savefile->WriteFloat( flashIn );
	savefile->WriteFloat( flashOut );

	savefile->WriteFloat( delay );

	savefile->WriteString( flashInSound );
	savefile->WriteString( flashOutSound );

	savefile->WriteObject( switchToCamera );

	savefile->WriteFloat( fovSetting.GetStartTime() );
	savefile->WriteFloat( fovSetting.GetDuration() );
	savefile->WriteFloat( fovSetting.GetStartValue() );
	savefile->WriteFloat( fovSetting.GetEndValue() );

	savefile->WriteBool( soundFaded );
	savefile->WriteBool( restoreOnTrigger );
}

/*
================
Target_ReadInfluenceEntityNumber

The influence lists hold entity numbers, which index gameLocal.entities.
================
*/
static int Target_ReadInfluenceEntityNumber( idRestoreGame *savefile ) {
	int itemNum;
	savefile->ReadInt( itemNum );
	if ( itemNum < 0 || itemNum >= MAX_GENTITIES ) {
		savefile->Error( "idTarget_SetInfluence::Restore: invalid entity number %d", itemNum );
	}
	return itemNum;
}

/*
================
idTarget_SetInfluence::Restore
================
*/
void idTarget_SetInfluence::Restore( idRestoreGame *savefile ) {
	int i, num;
	float set;

	savefile->ReadInt( num );
	if ( num < 0 || num > MAX_SAVEGAME_TARGET_INFLUENCE_ITEMS ) {
		savefile->Error( "idTarget_SetInfluence::Restore: invalid light list count %d", num );
	}
	for( i = 0; i < num; i++ ) {
		lightList.Append( Target_ReadInfluenceEntityNumber( savefile ) );
	}

	savefile->ReadInt( num );
	if ( num < 0 || num > MAX_SAVEGAME_TARGET_INFLUENCE_ITEMS ) {
		savefile->Error( "idTarget_SetInfluence::Restore: invalid gui list count %d", num );
	}
	for( i = 0; i < num; i++ ) {
		guiList.Append( Target_ReadInfluenceEntityNumber( savefile ) );
	}

	savefile->ReadInt( num );
	if ( num < 0 || num > MAX_SAVEGAME_TARGET_INFLUENCE_ITEMS ) {
		savefile->Error( "idTarget_SetInfluence::Restore: invalid sound list count %d", num );
	}
	for( i = 0; i < num; i++ ) {
		soundList.Append( Target_ReadInfluenceEntityNumber( savefile ) );
	}

	savefile->ReadInt( num );
	if ( num < 0 || num > MAX_SAVEGAME_TARGET_INFLUENCE_ITEMS ) {
		savefile->Error( "idTarget_SetInfluence::Restore: invalid generic list count %d", num );
	}
	for ( i = 0; i < num; i++ ) {
		genericList.Append( Target_ReadInfluenceEntityNumber( savefile ) );
	}

	savefile->ReadFloat( flashIn );
	savefile->ReadFloat( flashOut );

	savefile->ReadFloat( delay );

	savefile->ReadString( flashInSound );
	savefile->ReadString( flashOutSound );

	savefile->ReadObject( switchToCamera );

	savefile->ReadFloat( set );
	fovSetting.SetStartTime( set );
	savefile->ReadFloat( set );
	fovSetting.SetDuration( set );
	savefile->ReadFloat( set );
	fovSetting.SetStartValue( set );
	savefile->ReadFloat( set );
	fovSetting.SetEndValue( set );

	savefile->ReadBool( soundFaded );
	savefile->ReadBool( restoreOnTrigger );
}

/*
================
idTarget_SetInfluence::Spawn
================
*/
void idTarget_SetInfluence::Spawn() {
	PostEventMS( &EV_GatherEntities, 0 );
	flashIn = spawnArgs.GetFloat( "flashIn", "0" );
	flashOut = spawnArgs.GetFloat( "flashOut", "0" );
	flashInSound = spawnArgs.GetString( "snd_flashin" );
	flashOutSound = spawnArgs.GetString( "snd_flashout" );
	delay = spawnArgs.GetFloat( "delay" );
	soundFaded = false;
	restoreOnTrigger = false;

	// always allow during cinematics
	cinematic = true;
}

/*
================
idTarget_SetInfluence::Event_Flash
================
*/
void idTarget_SetInfluence::Event_Flash( float flash, int out ) {
	idPlayer *player = gameLocal.GetLocalPlayer();
	player->playerView.Fade( idVec4( 1, 1, 1, 1 ), flash );
	const idSoundShader *shader = NULL;
	if ( !out && flashInSound.Length() ){
		shader = declManager->FindSound( flashInSound );
		player->StartSoundShader( shader, SND_CHANNEL_VOICE, 0, false, NULL );
	} else if ( out && ( flashOutSound.Length() || flashInSound.Length() ) ) {
		shader = declManager->FindSound( flashOutSound.Length() ? flashOutSound : flashInSound );
		player->StartSoundShader( shader, SND_CHANNEL_VOICE, 0, false, NULL );
	}
	PostEventSec( &EV_ClearFlash, flash, flash );
}


/*
================
idTarget_SetInfluence::Event_ClearFlash
================
*/
void idTarget_SetInfluence::Event_ClearFlash( float flash ) {
	idPlayer *player = gameLocal.GetLocalPlayer();
	player->playerView.Fade( vec4_zero , flash );		
}
/*
================
idTarget_SetInfluence::Event_GatherEntities
================
*/
void idTarget_SetInfluence::Event_GatherEntities() {
	int i, listedEntities;
	idEntity *entityList[ MAX_GENTITIES ];

	bool lights = spawnArgs.GetBool( "effect_lights" );
	bool sounds = spawnArgs.GetBool( "effect_sounds" );
	bool guis = spawnArgs.GetBool( "effect_guis" );
	bool models = spawnArgs.GetBool( "effect_models" );
	bool vision = spawnArgs.GetBool( "effect_vision" );
	bool targetsOnly = spawnArgs.GetBool( "targetsOnly" );

	lightList.Clear();
	guiList.Clear();
	soundList.Clear();

	if ( spawnArgs.GetBool( "effect_all" ) ) {
		lights = sounds = guis = models = vision = true;
	}

	if ( targetsOnly ) {
		listedEntities = targets.Num();
		for ( i = 0; i < listedEntities; i++ ) {
			entityList[i] = targets[i].GetEntity();
		}
	} else {
		float radius = spawnArgs.GetFloat( "radius" );
		listedEntities = gameLocal.EntitiesWithinRadius( GetPhysics()->GetOrigin(), radius, entityList, MAX_GENTITIES );
	}

	for( i = 0; i < listedEntities; i++ ) {
		idEntity *ent = entityList[ i ];
		if ( ent ) {
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
			if ( lights && ent->IsType( idLight::GetClassType() ) && ent->spawnArgs.FindKey( "color_demonic" ) ) {
// RAVEN END
				lightList.Append( ent->entityNumber );
				continue;
			}
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
			if ( sounds && ent->IsType( idSound::GetClassType() ) && ent->spawnArgs.FindKey( "snd_demonic" ) ) {
// RAVEN END
				soundList.Append( ent->entityNumber );
				continue;
			}
			if ( guis && ent->GetRenderEntity() && ent->GetRenderEntity()->gui[ 0 ] && ent->spawnArgs.FindKey( "gui_demonic" ) ) {
				guiList.Append( ent->entityNumber );
				continue;
			}
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
			if ( ent->IsType( idStaticEntity::GetClassType() ) && ent->spawnArgs.FindKey( "color_demonic" ) ) {
// RAVEN END
				genericList.Append( ent->entityNumber );
				continue;
			}
		}
	}
	idStr temp;
	temp = spawnArgs.GetString( "switchToView" );
	switchToCamera = ( temp.Length() ) ? gameLocal.FindEntity( temp ) : NULL;

}

/*
================
idTarget_SetInfluence::Event_Activate
================
*/
void idTarget_SetInfluence::Event_Activate( idEntity *activator ) {
	int i, j;
	idEntity *ent;
	idLight *light;
	idSound *sound;
	idStaticEntity *generic;
	const char *parm;
	const char *skin;
	bool update;
	idVec3 color;
	idVec4 colorTo;
	idPlayer *player;

	player = gameLocal.GetLocalPlayer();

	if ( spawnArgs.GetBool( "triggerActivate" ) ) {
		if ( restoreOnTrigger ) {
			ProcessEvent( &EV_RestoreInfluence );
			restoreOnTrigger = false;
			return;
		}
		restoreOnTrigger = true;
	}

	float fadeTime = spawnArgs.GetFloat( "fadeWorldSounds" );

	if ( delay > 0.0f ) {
		PostEventSec( &EV_Activate, delay, activator );
		delay = 0.0f;
		// start any sound fading now
		if ( fadeTime ) {
			soundSystem->FadeSoundClasses( SOUNDWORLD_GAME, 0, -40.0f, fadeTime );
			soundFaded = true;
		}
		return;
	} else if ( fadeTime && !soundFaded ) {
		soundSystem->FadeSoundClasses( SOUNDWORLD_GAME, 0, -40.0f, fadeTime );
		soundFaded = true;
	}

	if ( spawnArgs.GetBool( "triggerTargets" ) ) {
		ActivateTargets( activator );
	}

	if ( flashIn ) {
		PostEventSec( &EV_Flash, 0.0f, flashIn, 0 );
	}

	parm = spawnArgs.GetString( "snd_influence" );
	if ( parm && *parm ) {
		PostEventSec( &EV_StartSoundShader, flashIn, parm, SND_CHANNEL_ANY );
	}

	if ( switchToCamera ) {
		switchToCamera->PostEventSec( &EV_Activate, flashIn + 0.05f, this );
	}

// RAVEN BEGIN
// mekberg: allow for initial fov and both fovs.
	int fov = spawnArgs.GetInt( "fov" );
	int fovInitial = spawnArgs.GetInt( "fov_initial" );
	if ( fov && fovInitial) {
		fovSetting.Init( gameLocal.time, SEC2MS( spawnArgs.GetFloat( "fovTime" ) ), fovInitial, fov );
		BecomeActive( TH_THINK );
	} else if ( fov ) {
		fovSetting.Init( gameLocal.time, SEC2MS( spawnArgs.GetFloat( "fovTime" ) ), player->DefaultFov(), fov );
		BecomeActive( TH_THINK );
	} else if ( fovInitial ) {
		fovSetting.Init( gameLocal.time, SEC2MS( spawnArgs.GetFloat( "fovTime" ) ), fovInitial, player->DefaultFov() );
		BecomeActive( TH_THINK );
	}
// RAVEN END

	for ( i = 0; i < genericList.Num(); i++ ) {
		ent = gameLocal.entities[genericList[i]];
		if ( ent == NULL ) {
			continue;
		}
		generic = static_cast<idStaticEntity*>( ent );
		color = generic->spawnArgs.GetVector( "color_demonic" );
		colorTo.Set( color.x, color.y, color.z, 1.0f );
		generic->Fade( colorTo, spawnArgs.GetFloat( "fade_time", "0.25" ) );
	}

	for ( i = 0; i < lightList.Num(); i++ ) {
		ent = gameLocal.entities[lightList[i]];
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
		if ( ent == NULL || !ent->IsType( idLight::GetClassType() ) ) {
// RAVEN END
			continue;
		}
		light = static_cast<idLight *>(ent);
		parm = light->spawnArgs.GetString( "mat_demonic" );
		if ( parm && *parm ) {
			light->SetShader( parm );
		}
		
		color = light->spawnArgs.GetVector( "_color" );
		color = light->spawnArgs.GetVector( "color_demonic", color.ToString() );
		colorTo.Set( color.x, color.y, color.z, 1.0f );
		light->Fade( colorTo, spawnArgs.GetFloat( "fade_time", "0.25" ) );
	}

	for ( i = 0; i < soundList.Num(); i++ ) {
		ent = gameLocal.entities[soundList[i]];
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
		if ( ent == NULL || !ent->IsType( idSound::GetClassType() ) ) {
// RAVEN END
			continue;
		}
		sound = static_cast<idSound *>(ent);
		parm = sound->spawnArgs.GetString( "snd_demonic" );
		if ( parm && *parm ) {
			if ( sound->spawnArgs.GetBool( "overlayDemonic" ) ) {
				sound->StartSound( "snd_demonic", SND_CHANNEL_DEMONIC, 0, false, NULL );
			} else {
				sound->StopSound( SND_CHANNEL_ANY, false );
				sound->SetSound( parm );
			}
		}
	}

	for ( i = 0; i < guiList.Num(); i++ ) {
		ent = gameLocal.entities[guiList[i]];
		if ( ent == NULL || ent->GetRenderEntity() == NULL ) {
			continue;
		}
		update = false;
		for ( j = 0; j < MAX_RENDERENTITY_GUI; j++ ) {
			if ( ent->GetRenderEntity()->gui[ j ] && ent->spawnArgs.FindKey( j == 0 ? "gui_demonic" : va( "gui_demonic%d", j+1 ) ) ) {
				ent->GetRenderEntity()->gui[ j ] = uiManager->FindGui( ent->spawnArgs.GetString( j == 0 ? "gui_demonic" : va( "gui_demonic%d", j+1 ) ), true );
				update = true;
			}
		}
		if ( update ) {
			ent->UpdateVisuals();
			ent->Present();
		}
	
	}

	player->SetInfluenceLevel( spawnArgs.GetInt( "influenceLevel" ) );

	int snapAngle = spawnArgs.GetInt( "snapAngle" );
	if ( snapAngle ) {
		idAngles ang( 0, snapAngle, 0 );
		player->SetViewAngles( ang );
		player->SetAngles( ang );
	}

	if ( spawnArgs.GetBool( "effect_vision" ) ) {
		parm = spawnArgs.GetString( "mtrVision" );
		skin = spawnArgs.GetString( "skinVision" );
		player->SetInfluenceView( parm, skin, spawnArgs.GetInt( "visionRadius" ), this ); 
	}

	parm = spawnArgs.GetString( "mtrWorld" );
	if ( parm && *parm ) {
		gameLocal.SetGlobalMaterial( declManager->FindMaterial( parm ) );
	}

	if ( !restoreOnTrigger ) {
		PostEventMS( &EV_RestoreInfluence, SEC2MS( spawnArgs.GetFloat( "time" ) ) );
	}
}

/*
================
idTarget_SetInfluence::Think
================
*/
void idTarget_SetInfluence::Think( void ) {
	if ( thinkFlags & TH_THINK ) {
		idPlayer *player = gameLocal.GetLocalPlayer();
		player->SetInfluenceFov( fovSetting.GetCurrentValue( gameLocal.time ) );
		if ( fovSetting.IsDone( gameLocal.time ) ) {
			if ( !spawnArgs.GetBool( "leaveFOV" ) ) {
				player->SetInfluenceFov( 0 );
			}
			BecomeInactive( TH_THINK );
		}
	} else {
		BecomeInactive( TH_ALL );
	}
}


/*
================
idTarget_SetInfluence::Event_RestoreInfluence
================
*/
void idTarget_SetInfluence::Event_RestoreInfluence() {
	int i, j;
	idEntity *ent;
	idLight *light;
	idSound *sound;
	idStaticEntity *generic;
	bool update;
	idVec3 color;
	idVec4 colorTo;

	if ( flashOut ) {
		PostEventSec( &EV_Flash, 0.0f, flashOut, 1 );
	}

	if ( switchToCamera ) {
		switchToCamera->PostEventMS( &EV_Activate, 0.0f, this );
	}

	for ( i = 0; i < genericList.Num(); i++ ) {
		ent = gameLocal.entities[genericList[i]];
		if ( ent == NULL ) {
			continue;
		}
		generic = static_cast<idStaticEntity*>( ent );
		colorTo.Set( 1.0f, 1.0f, 1.0f, 1.0f );
		generic->Fade( colorTo, spawnArgs.GetFloat( "fade_time", "0.25" ) );
	}

	for ( i = 0; i < lightList.Num(); i++ ) {
		ent = gameLocal.entities[lightList[i]];
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
		if ( ent == NULL || !ent->IsType( idLight::GetClassType() ) ) {
// RAVEN END
			continue;
		}
		light = static_cast<idLight *>(ent);
		if ( !light->spawnArgs.GetBool( "leave_demonic_mat" ) ) {
			const char *texture = light->spawnArgs.GetString( "texture", "lights/squarelight1" );
			light->SetShader( texture );
		}
		color = light->spawnArgs.GetVector( "_color" );
		colorTo.Set( color.x, color.y, color.z, 1.0f );
		light->Fade( colorTo, spawnArgs.GetFloat( "fade_time", "0.25" ) );
	}

	for ( i = 0; i < soundList.Num(); i++ ) {
		ent = gameLocal.entities[soundList[i]];
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
		if ( ent == NULL || !ent->IsType( idSound::GetClassType() ) ) {
// RAVEN END
			continue;
		}
		sound = static_cast<idSound *>(ent);
		sound->StopSound( SND_CHANNEL_ANY, false );
		sound->SetSound( sound->spawnArgs.GetString( "s_shader" ) );
	}

	for ( i = 0; i < guiList.Num(); i++ ) {
		ent = gameLocal.entities[guiList[i]];
		if ( ent == NULL || GetRenderEntity() == NULL ) {
			continue;
		}
		update = false;
		for( j = 0; j < MAX_RENDERENTITY_GUI; j++ ) {
			if ( ent->GetRenderEntity()->gui[ j ] ) {
				ent->GetRenderEntity()->gui[ j ] = uiManager->FindGui( ent->spawnArgs.GetString( j == 0 ? "gui" : va( "gui%d", j+1 ) ) );
				update = true;
			}
		}
		if ( update ) {
			ent->UpdateVisuals();
			ent->Present();
		}
	}

	idPlayer *player = gameLocal.GetLocalPlayer();
	player->SetInfluenceLevel( 0 );
	player->SetInfluenceView( NULL, NULL, 0.0f, NULL );
	player->SetInfluenceFov( 0 );
	gameLocal.SetGlobalMaterial( NULL );
	float fadeTime = spawnArgs.GetFloat( "fadeWorldSounds" );
	if ( fadeTime ) {
		soundSystem->FadeSoundClasses( SOUNDWORLD_GAME, 0, 0.0f, fadeTime / 2.0f );
	}

}

/*
===============================================================================

idTarget_SetKeyVal

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_SetKeyVal )
	EVENT( EV_Activate,	idTarget_SetKeyVal::Event_Activate )
END_CLASS

/*
================
idTarget_SetKeyVal::Event_Activate
================
*/
void idTarget_SetKeyVal::Event_Activate( idEntity *activator ) {
	int i;
	idStr key, val;
	idEntity *ent;
	const idKeyValue *kv;
	int n;

	for( i = 0; i < targets.Num(); i++ ) {
		ent = targets[ i ].GetEntity();
		if ( ent ) {
			kv = spawnArgs.MatchPrefix("keyval");
			while ( kv ) {
				n = kv->GetValue().Find( ";" );
				if ( n > 0 ) {
					key = kv->GetValue().Left( n );
					val = kv->GetValue().Right( kv->GetValue().Length() - n - 1 );
					ent->spawnArgs.Set( key, val );
					for ( int j = 0; j < MAX_RENDERENTITY_GUI; j++ ) {
						if ( ent->GetRenderEntity()->gui[ j ] ) {
							if ( idStr::Icmpn( key, "gui_", 4 ) == 0 ) {
								ent->GetRenderEntity()->gui[ j ]->SetStateString( key, val );
								ent->GetRenderEntity()->gui[ j ]->StateChanged( gameLocal.time );
							}
						}
					}
				}
				kv = spawnArgs.MatchPrefix( "keyval", kv );
			}
			ent->UpdateChangeableSpawnArgs( NULL );
			ent->UpdateVisuals();
			ent->Present();
		}
	}
}

/*
===============================================================================

idTarget_SetFov

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_SetFov )
	EVENT( EV_Activate,	idTarget_SetFov::Event_Activate )
END_CLASS


/*
================
idTarget_SetFov::Save
================
*/
void idTarget_SetFov::Save( idSaveGame *savefile ) const {

	savefile->WriteFloat( fovSetting.GetStartTime() );
	savefile->WriteFloat( fovSetting.GetDuration() );
	savefile->WriteFloat( fovSetting.GetStartValue() );
	savefile->WriteFloat( fovSetting.GetEndValue() );
}

/*
================
idTarget_SetFov::Restore
================
*/
void idTarget_SetFov::Restore( idRestoreGame *savefile ) {
	float setting;

	savefile->ReadFloat( setting );
	fovSetting.SetStartTime( setting );
	savefile->ReadFloat( setting );
	fovSetting.SetDuration( setting );
	savefile->ReadFloat( setting );
	fovSetting.SetStartValue( setting );
	savefile->ReadFloat( setting );
	fovSetting.SetEndValue( setting );

	fovSetting.GetCurrentValue( gameLocal.time );
}

/*
================
idTarget_SetFov::Event_Activate
================
*/
void idTarget_SetFov::Event_Activate( idEntity *activator ) {
	// always allow during cinematics
	cinematic = true;

	idPlayer *player = gameLocal.GetLocalPlayer();
	fovSetting.Init( gameLocal.time, SEC2MS( spawnArgs.GetFloat( "time" ) ), player ? player->DefaultFov() : g_fov.GetFloat(), spawnArgs.GetFloat( "fov" ) );
	BecomeActive( TH_THINK );
}

/*
================
idTarget_SetFov::Think
================
*/
void idTarget_SetFov::Think( void ) {
	if ( thinkFlags & TH_THINK ) {
		idPlayer *player = gameLocal.GetLocalPlayer();
		player->SetInfluenceFov( fovSetting.GetCurrentValue( gameLocal.time ) );
		if ( fovSetting.IsDone( gameLocal.time ) ) {
			player->SetInfluenceFov( 0.0f );
			BecomeInactive( TH_THINK );
		}
	} else {
		BecomeInactive( TH_ALL );
	}
}


/*
===============================================================================

idTarget_SetPrimaryObjective

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_SetPrimaryObjective )
	EVENT( EV_Activate,	idTarget_SetPrimaryObjective::Event_Activate )
END_CLASS

/*
================
idTarget_SetPrimaryObjective::Event_Activate
================
*/
void idTarget_SetPrimaryObjective::Event_Activate( idEntity *activator ) {
	idPlayer *player = gameLocal.GetLocalPlayer();
	if ( player && player->objectiveSystem ) {
		player->objectiveSystem->SetStateString( "missionobjective", spawnArgs.GetString( "text", common->GetLocalizedString( "#str_104253" ) ) );
	}
}

// RAVEN BEGIN
// bdube: added database entry trigger
// twhitaker: removed database entry trigger
/*
===============================================================================

rvTarget_AddDatabaseEntry

===============================================================================
*/
/*
CLASS_DECLARATION( idTarget, rvTarget_AddDatabaseEntry )
	EVENT( EV_Activate,	rvTarget_AddDatabaseEntry::Event_Activate )
END_CLASS
*/
/*
================
rvTarget_AddDatabaseEntry::Event_Activate
================
*/
/*void rvTarget_AddDatabaseEntry::Event_Activate( idEntity *activator ) {
	idPlayer *player = gameLocal.GetLocalPlayer();
	if ( player ) { 
		player->GiveDatabaseEntry ( gameLocal.FindEntityDefDict ( spawnArgs.GetString ( "def_db", "" ) ) );
	}
}
*/
// jshepard: secret area trigger
/*
===============================================================================

rvTarget_SecretArea

===============================================================================
*/

CLASS_DECLARATION( idTarget, rvTarget_SecretArea )
	EVENT( EV_Activate,	rvTarget_SecretArea::Event_Activate )
END_CLASS

/*
================
rvTarget_SecretArea::Event_Activate
================
*/
void rvTarget_SecretArea::Event_Activate( idEntity *activator ) {
	idPlayer *player = gameLocal.GetLocalPlayer();
	if ( player ) { 
		player->DiscoverSecretArea( spawnArgs.GetString ( "description" ));
		if ( spawnArgs.GetBool( "jkx_secret" ) ) {
			const idSoundShader *sound = declManager->FindSound( spawnArgs.GetString( "snd_secret" ), false );
			if ( sound != NULL ) {
				idEntity *emitter = activator != NULL ? activator : this;
				emitter->StartSoundShader( sound, SND_CHANNEL_ANY, 0, false, NULL );
			}
			player->playerView.ShowJKXSecretNotice( );
		}
	}
}

/*
===============================================================================

rvTarget_BossBattle

===============================================================================
*/

const idEventDef EV_SetShieldPercent( "setShieldPercent", "f" );
const idEventDef EV_SetBossMaxHealth( "setMaxBossHealth", "f" );
const idEventDef EV_AllowShieldBar( "allowShieldBar", "f" );
const idEventDef EV_AllowShieldWarningBar( "allowShieldWarnBar", "f" );


CLASS_DECLARATION( idTarget, rvTarget_BossBattle )
	EVENT( EV_Activate,	rvTarget_BossBattle::Event_Activate )
	EVENT( EV_SetShieldPercent, rvTarget_BossBattle::Event_SetShieldPercent )
	EVENT( EV_SetBossMaxHealth, rvTarget_BossBattle::Event_SetBossMaxHealth )
	EVENT( EV_AllowShieldBar, rvTarget_BossBattle::Event_AllowShieldBar )
	EVENT( EV_AllowShieldWarningBar, rvTarget_BossBattle::Event_AllowShieldWarningBar )
END_CLASS

/*
================
rvTarget_BossBattle::Event_Activate
================
*/
void rvTarget_BossBattle::Event_Activate( idEntity *activator ) {
	idPlayer* player = gameLocal.GetLocalPlayer();
	idEntity* enemy  = gameLocal.FindEntity ( spawnArgs.GetString ( "target" ) );
	if ( player && enemy ) { 
		player->StartBossBattle ( enemy );
	}
	
	StartSound ( "snd_activate", SND_CHANNEL_ANY, 0, false, NULL );
}


/*
================
rvTarget_BossBattle::Event_AllowShieldBar
================
*/
void rvTarget_BossBattle::Event_AllowShieldBar( float activate )
{
	idUserInterface *hud = gameLocal.GetLocalPlayer()->GetHud();
	if ( hud ) 
	{
		if( activate )	{
			hud->HandleNamedEvent( "showBossShieldBar" );
			hud->HandleNamedEvent( "updateBossShield" );
		} else {
			hud->HandleNamedEvent( "hideBossShieldBar" );
		}
	}
}

/*
================
rvTarget_BossBattle::Event_AllowShieldWarningBar
================
*/
void rvTarget_BossBattle::Event_AllowShieldWarningBar( float activate )
{
	idUserInterface *hud = gameLocal.GetLocalPlayer()->GetHud();
	if ( hud ) 
	{
		if( activate )	{
			hud->HandleNamedEvent( "showBossShieldWarn" );
			hud->HandleNamedEvent( "updateBossShield" );
		} else {
			hud->HandleNamedEvent( "hideBossShieldWarn" );
		}
	}
}

/*
================
rvTarget_BossBattle::Event_SetShieldPercent
================
*/
void rvTarget_BossBattle::Event_SetShieldPercent( float percent ) {

	idUserInterface *hud = gameLocal.GetLocalPlayer()->GetHud();
	if ( hud ) 
	{
		hud->SetStateFloat( "boss_shield_percent", percent );
		hud->HandleNamedEvent( "updateBossShield" );
	}
}

/*
================
rvTarget_BossBattle::Event_SetMaxBossHealth
================
*/
void rvTarget_BossBattle::Event_SetBossMaxHealth( float f ) {

	idUserInterface *hud = gameLocal.GetLocalPlayer()->GetHud();
	if ( hud ) 
	{

		hud->SetStateInt ( "boss_maxhealth",f );
	}
}

/*
===============================================================================

rvTarget_LaunchProjectile

===============================================================================
*/

const idEventDef EV_LaunchProjectile( "launchProjectile", "e" );
CLASS_DECLARATION( idTarget, rvTarget_LaunchProjectile )
	EVENT( EV_Activate,	rvTarget_LaunchProjectile::Event_Activate )
	EVENT( EV_LaunchProjectile,	rvTarget_LaunchProjectile::Event_LaunchProjectile )
END_CLASS

/*
================
rvTarget_LaunchProjectile::Spawn
================
*/
void rvTarget_LaunchProjectile::Spawn( void ) {
	if ( spawnArgs.GetBool( "start_on" ) ) {
		PostEventMS( &EV_Activate, 0, this );
	}
}

/*
================
rvTarget_LaunchProjectile::Event_LaunchProjectile
================
*/
void rvTarget_LaunchProjectile::Event_LaunchProjectile( idEntity *activator ) {
	const idDict*	projectileDict;
	idEntity*		ent;

	projectileDict = gameLocal.FindEntityDefDict ( spawnArgs.GetString ( "def_projectile" ), false );
	if ( !projectileDict ) {
		gameLocal.Error ( "Could not find entityDef '%s' for launch projectile target '%s'", spawnArgs.GetString ( "def_projectile" ), GetName() );
	}
	
	gameLocal.SpawnEntityDef( *projectileDict, &ent, false );
	if ( !ent ) {
		gameLocal.Error( "Could not spawn entityDef '%s'", projectileDict->GetString( "classname" ) );
	}
			
	if ( !ent->IsType( idProjectile::GetClassType() ) ) {
		gameLocal.Error( "'%s' is not an idProjectile", ent->GetClassname() );
	}	
	
	idVec3 dir;
	if ( targets.Num ( ) && targets[0] ) {
		dir = targets[0]->GetPhysics()->GetOrigin() - GetPhysics()->GetOrigin();
		dir.Normalize();
	} else {
		dir = GetPhysics()->GetAxis()[0];
	}

	idProjectile* proj = static_cast<idProjectile*>(ent);

	proj->Create( this, GetPhysics()->GetOrigin(), dir, this );
	proj->Launch( GetPhysics()->GetOrigin(), dir, GetPhysics()->GetLinearVelocity(), 0.0f, 1.0f );
	
	
	if ( targets.Num() && proj->IsType ( idGuidedProjectile::GetClassType ( ) ) ) {
		static_cast<idGuidedProjectile*>(proj)->GuideTo ( targets[0] );
	}

	if ( spawnArgs.GetFloat( "loop_interval" ) )
	{
		PostEventSec( &EV_Activate, spawnArgs.GetFloat( "loop_interval" ), activator );
	}
}

/*
================
rvTarget_LaunchProjectile::Event_Activate
================
*/
void rvTarget_LaunchProjectile::Event_Activate( idEntity *activator ) {
	
	idVec3 dir;
	if ( targets.Num ( ) && targets[0] ) {
		dir = targets[0]->GetPhysics()->GetOrigin() - GetPhysics()->GetOrigin();
		dir.Normalize();
	} else {
		dir = GetPhysics()->GetAxis()[0];
	}

	if ( spawnArgs.GetString( "fx_launch", NULL ) )
	{
		gameLocal.PlayEffect( gameLocal.GetEffect( spawnArgs, "fx_launch" ), GetPhysics()->GetOrigin(), dir.ToMat3() );
	}

	if ( spawnArgs.GetFloat( "delay" ) )
	{
		PostEventSec( &EV_LaunchProjectile, spawnArgs.GetFloat( "delay" ), activator );
		return;
	}
	ProcessEvent( &EV_LaunchProjectile, activator );
}

/*
===============================================================================

rvTarget_ExitArea

===============================================================================
*/

CLASS_DECLARATION( idTarget, rvTarget_ExitAreaAlert )
	EVENT( EV_Activate,	rvTarget_ExitAreaAlert::Event_Activate )
END_CLASS

void rvTarget_ExitAreaAlert::Event_Activate( idEntity *activator )	{
	gameLocal.UpdateEndLevel();
}

/*
===============================================================================

rvTarget_AmmoStash

===============================================================================
*/

int CompareAmmoData( const void* ammo1, const void* ammo2)	{
	if ((( ammodata_t *)ammo2)->percentFull > (( ammodata_t *)ammo1)->percentFull )	{
		return -1;
	} else	{
		return 1;
	}
}

CLASS_DECLARATION( idTarget, rvTarget_AmmoStash )
	EVENT( EV_Activate,	rvTarget_AmmoStash::Event_Activate )
END_CLASS

void rvTarget_AmmoStash::Event_Activate( idEntity *activator )	{

	const idKeyValue*	kv;
	idPlayer*			player;
	int					typeCount;
	idEntity*			entAmmo;
	idItem*				item;
	idDict				args;


	player = gameLocal.GetLocalPlayer();

	//set up the array
	memset( AmmoArray, 0, sizeof( ammodata_t) * AMMO_ARRAY_SIZE);
	for( int t= 0; t < AMMO_ARRAY_SIZE; t++)	{
		AmmoArray[ t ].percentFull = 2.0f;
	}

	// we only check for certain types of ammo.
	kv = spawnArgs.MatchPrefix ( "def_ammo", NULL );
	if ( kv ) {
		kv->GetValue();
		for ( typeCount = 0; typeCount < AMMO_ARRAY_SIZE && kv; kv = spawnArgs.MatchPrefix ( "def_ammo", kv ) ) {

			AmmoArray[ typeCount ].ammoName = kv->GetValue();
			AmmoArray[ typeCount ].ammoIndex = player->inventory.AmmoIndexForAmmoClass( AmmoArray[ typeCount ].ammoName.c_str() );

			//check and see how much ammo this weapon can hold...
			AmmoArray[ typeCount ].ammoMax = player->inventory.MaxAmmoForAmmoClass( player, AmmoArray[ typeCount ].ammoName.c_str() );
		
			//and the current amount
			AmmoArray[ typeCount ].ammoCount = player->inventory.HasAmmo( AmmoArray[ typeCount ].ammoIndex, 1);

			if( AmmoArray[ typeCount ].ammoMax > 0)	{
				AmmoArray[ typeCount ].percentFull = float( AmmoArray[ typeCount ].ammoCount / AmmoArray[ typeCount ].ammoMax );
			} else	{
				AmmoArray[ typeCount ].percentFull = 2.0f;
			}
			
			//increment
			typeCount++;
		}
		
	} else {
		gameLocal.Warning("Bad ammo data on rvTarget_AmmoStash '%s'", this->GetName());
		return;
	}

	//TEMP: print out the ammo counts
	//for( int t= 0; t < AMMO_ARRAY_SIZE; t++)	{
	//	gameLocal.Printf("Ammo %d is %s and %f full\n", t, AmmoArray[ t ].ammoName.c_str(), AmmoArray[ t].percentFull);
	//}
	
	//sort the types of ammo by need. The most-needed ammo will be placed.
	qsort( ( void * )AmmoArray, AMMO_ARRAY_SIZE ,sizeof( ammodata_t), CompareAmmoData );						

	//TEMP: print out the ammo counts
	//gameLocal.Printf("--------------------------------\nresorting\n--------------------------------\n" );
	//for( int t= 0; t < AMMO_ARRAY_SIZE; t++)	{
	//	gameLocal.Printf("Ammo %d is %s and %f full\n", t, AmmoArray[ t ].ammoName.c_str(), AmmoArray[ t].percentFull);
	//}	

	int i;
	//run through our targets until we have no more targets.
	for ( i = targets.Num() - 1; i >= 0; i -- ) {
		idEntity* ent;
		ent = targets[i];
		if ( idStr::Icmp ( ent->spawnArgs.GetString ( "classname" ), "target_null" ) ) {
			continue;
		}
	
		//drop the most needed ammo at ent's location.
		args.Set	   ( "origin",			ent->GetPhysics()->GetOrigin().ToString() );
		args.SetFloat  ( "angle",			ent->GetPhysics()->GetAxis().ToAngles()[YAW] );
		args.Set	   ( "classname",		AmmoArray[ 0 ].ammoName );	

		gameLocal.SpawnEntityDef ( args, &entAmmo );
		
		//now assume that the item was picked up.
		item = static_cast< idItem* >(entAmmo);		
		kv = entAmmo->spawnArgs.MatchPrefix ( "inv_ammo", NULL );
		
		if( kv )	{
			
			//add the ammo as if the player picked it up
			AmmoArray[ 0 ].ammoCount +=  atoi(kv->GetValue().c_str());
			AmmoArray[ 0 ].percentFull = (float)AmmoArray[ 0 ].ammoCount / (float)AmmoArray[ 0 ].ammoMax;

			//resort the ammo.
			qsort( ( void * )AmmoArray, AMMO_ARRAY_SIZE ,sizeof( ammodata_t), CompareAmmoData );		

			
			//TEMP: print out the ammo counts
			//gameLocal.Printf("--------------------------------\nresorting\n--------------------------------\n" );
			//for( int t= 0; t < AMMO_ARRAY_SIZE; t++)	{
			//	gameLocal.Printf("Ammo %d is %s and %f full\n", t, AmmoArray[ t ].ammoName.c_str(), AmmoArray[ t].percentFull);
			//}				
		} else {
			gameLocal.Warning("Bad ammo data on target_ammostash '%s'", this->GetName());
			return;
		}
	}	

}

/*
===============================================================================

rvTarget_TetherAI

===============================================================================
*/

CLASS_DECLARATION( idTarget, rvTarget_TetherAI )
	EVENT( EV_Activate,	rvTarget_TetherAI::Event_Activate )
END_CLASS

/*
================
rvTarget_TetherAI::Event_Activate
================
*/
void rvTarget_TetherAI::Event_Activate( idEntity *activator ) {
	int i;
	if ( activator->IsType ( idAI::GetClassType() ) ) {
		activator->ProcessEvent ( &EV_Activate, this );
	}
	
	// All targetted AI will be activated with the tether AI entity
	for ( i = 0; i < targets.Num(); i ++ ) {
		if ( !targets[i] ) {
			continue;
		}
		if ( targets[i]->IsType ( idAI::GetClassType() ) ) {
			targets[i]->ProcessEvent ( &EV_Activate, this );
		}
	}			
}
/*
===============================================================================

rvTarget_Nailable

===============================================================================
*/

CLASS_DECLARATION( idTarget, rvTarget_Nailable )
END_CLASS
void rvTarget_Nailable::Spawn() {

	//InitDefaultPhysics( origin, axis );

//	int contents = GetPhysics()->GetContents();
//	contents &= CONTENTS_BODY;
//	contents &= CONTENTS_SOLID;
	GetPhysics()->SetContents( MASK_SHOT_BOUNDINGBOX );

}

// RAVEN END

/*
===============================================================================

idTarget_LockDoor

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_LockDoor )
	EVENT( EV_Activate,	idTarget_LockDoor::Event_Activate )
END_CLASS

/*
================
idTarget_LockDoor::Event_Activate
================
*/
void idTarget_LockDoor::Event_Activate( idEntity *activator ) {
	int i;
	idEntity *ent;
	int lock;

	lock = spawnArgs.GetInt( "locked", "1" );
	for( i = 0; i < targets.Num(); i++ ) {
		ent = targets[ i ].GetEntity();
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
		if ( ent && ent->IsType( idDoor::GetClassType() ) ) {
// RAVEN END
			if ( static_cast<idDoor *>( ent )->IsLocked() ) {
				static_cast<idDoor *>( ent )->Lock( 0 );
			} else {
				static_cast<idDoor *>( ent )->Lock( lock );
			}
		}
	}
}

/*
===============================================================================

idTarget_CallObjectFunction

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_CallObjectFunction )
	EVENT( EV_Activate,	idTarget_CallObjectFunction::Event_Activate )
END_CLASS

/*
================
idTarget_CallObjectFunction::Event_Activate
================
*/
void idTarget_CallObjectFunction::Event_Activate( idEntity *activator ) {
	int					i;
	idEntity			*ent;
	const function_t	*func;
	const char			*funcName;
	idThread			*thread;

	funcName = spawnArgs.GetString( "call" );
	for( i = 0; i < targets.Num(); i++ ) {
		ent = targets[ i ].GetEntity();
		if ( ent && ent->scriptObject.HasObject() ) {
			func = ent->scriptObject.GetFunction( funcName );
			if ( !func ) {
				gameLocal.Error( "Function '%s' not found on entity '%s' for function call from '%s'", funcName, ent->name.c_str(), name.c_str() );
			}
			if ( func->type->NumParameters() != 1 ) {
				gameLocal.Error( "Function '%s' on entity '%s' has the wrong number of parameters for function call from '%s'", funcName, ent->name.c_str(), name.c_str() );
			}
			if ( !ent->scriptObject.GetTypeDef()->Inherits( func->type->GetParmType( 0 ) ) ) {
				gameLocal.Error( "Function '%s' on entity '%s' is the wrong type for function call from '%s'", funcName, ent->name.c_str(), name.c_str() );
			}
			// create a thread and call the function
// RAVEN BEGIN
// mwhitlock: Dynamic memory consolidation
			RV_PUSH_HEAP_MEM(this);
// RAVEN END
			thread = new idThread();
// RAVEN BEGIN
// mwhitlock: Dynamic memory consolidation
			RV_POP_HEAP();
// RAVEN END
			thread->CallFunction( ent, func, true );
			thread->Start();
		}
	}
}


/*
===============================================================================

idTarget_EnableLevelWeapons

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_EnableLevelWeapons )
	EVENT( EV_Activate,	idTarget_EnableLevelWeapons::Event_Activate )
END_CLASS

/*
================
idTarget_EnableLevelWeapons::Event_Activate
================
*/
void idTarget_EnableLevelWeapons::Event_Activate( idEntity *activator ) {
	int i;
	const char *weap;

	gameLocal.world->spawnArgs.SetBool( "no_Weapons", spawnArgs.GetBool( "disable" ) );

	if ( spawnArgs.GetBool( "disable" ) ) {
		for( i = 0; i < gameLocal.numClients; i++ ) {
			if ( gameLocal.entities[ i ] ) {
				gameLocal.entities[ i ]->ProcessEvent( &EV_Player_DisableWeapon );
			}
		}
	} else {
		weap = spawnArgs.GetString( "weapon" );
		for( i = 0; i < gameLocal.numClients; i++ ) {
			if ( gameLocal.entities[ i ] ) {
				gameLocal.entities[ i ]->ProcessEvent( &EV_Player_EnableWeapon );
				if ( weap && weap[ 0 ] ) {
					gameLocal.entities[ i ]->PostEventSec( &EV_Player_SelectWeapon, 0.5f, weap );
				}
			}
		}
	}
}

/*
===============================================================================

idTarget_Tip

===============================================================================
*/

const idEventDef EV_TipOff( "<TipOff>" );
extern const idEventDef EV_GetPlayerPos( "<getplayerpos>" );

CLASS_DECLARATION( idTarget, idTarget_Tip )
	EVENT( EV_Activate,		idTarget_Tip::Event_Activate )
	EVENT( EV_TipOff,		idTarget_Tip::Event_TipOff )
	EVENT( EV_GetPlayerPos,	idTarget_Tip::Event_GetPlayerPos )
END_CLASS


/*
================
idTarget_Tip::idTarget_Tip
================
*/
idTarget_Tip::idTarget_Tip( void ) {
	playerPos.Zero();
}

/*
================
idTarget_Tip::Spawn
================
*/
void idTarget_Tip::Spawn( void ) {
}

/*
================
idTarget_Tip::Save
================
*/
void idTarget_Tip::Save( idSaveGame *savefile ) const {
	savefile->WriteVec3( playerPos );
}

/*
================
idTarget_Tip::Restore
================
*/
void idTarget_Tip::Restore( idRestoreGame *savefile ) {
	savefile->ReadVec3( playerPos );
}

/*
================
idTarget_Tip::Event_Activate
================
*/
void idTarget_Tip::Event_GetPlayerPos( void ) {
	idPlayer *player = gameLocal.GetLocalPlayer();
	if ( player ) {
		playerPos = player->GetPhysics()->GetOrigin();
		PostEventMS( &EV_TipOff, 100 );
	}
}

/*
================
idTarget_Tip::Event_Activate
================
*/
void idTarget_Tip::Event_Activate( idEntity *activator ) {
	idPlayer *player = gameLocal.GetLocalPlayer();
	if ( player ) {
		if ( player->IsTipVisible() ) {
			PostEventSec( &EV_Activate, 5.1f, activator );
			return;
		}
		player->ShowTip( spawnArgs.GetString( "text_title" ), spawnArgs.GetString( "text_tip" ), false );
		PostEventMS( &EV_GetPlayerPos, 2000 );
	}
}

/*
================
idTarget_Tip::Event_TipOff
================
*/
void idTarget_Tip::Event_TipOff( void ) {
	idPlayer *player = gameLocal.GetLocalPlayer();
	if ( player ) {
		idVec3 v = player->GetPhysics()->GetOrigin() - playerPos;
		if ( v.Length() > 96.0f ) {
			player->HideTip();
		} else {
			PostEventMS( &EV_TipOff, 100 );
		}
	}
}


/*
===============================================================================

idTarget_GiveSecurity

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_GiveSecurity )
EVENT( EV_Activate,	idTarget_GiveSecurity::Event_Activate )
END_CLASS

/*
================
idTarget_GiveEmail::Event_Activate
================
*/
void idTarget_GiveSecurity::Event_Activate( idEntity *activator ) {
// RAVEN BEGIN
// bdube: not using security
/*
	idPlayer *player = gameLocal.GetLocalPlayer();
	if ( player ) {
		player->GiveSecurity( spawnArgs.GetString( "text_security" ) );
	}
*/
// RAVEN END
}


/*
===============================================================================

idTarget_RemoveWeapons

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_RemoveWeapons )
EVENT( EV_Activate,	idTarget_RemoveWeapons::Event_Activate )
END_CLASS

/*
================
idTarget_RemoveWeapons::Event_Activate
================
*/
void idTarget_RemoveWeapons::Event_Activate( idEntity *activator ) {
	for( int i = 0; i < gameLocal.numClients; i++ ) {
		if ( gameLocal.entities[ i ] ) {
			idPlayer *player = static_cast< idPlayer* >( gameLocal.entities[i] );
			const idKeyValue *kv = spawnArgs.MatchPrefix( "weapon", NULL );
			while ( kv ) {
				player->RemoveWeapon( kv->GetValue() );
				kv = spawnArgs.MatchPrefix( "weapon", kv );
			}
// RAVEN BEGIN
// bdube: default to initial weapon
			player->SelectWeapon( 0, true );
// RAVEN END
		}
	}
}


/*
===============================================================================

idTarget_LevelTrigger

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_LevelTrigger )
EVENT( EV_Activate,	idTarget_LevelTrigger::Event_Activate )
END_CLASS

/*
================
idTarget_LevelTrigger::Event_Activate
================
*/
void idTarget_LevelTrigger::Event_Activate( idEntity *activator ) {
	for( int i = 0; i < gameLocal.numClients; i++ ) {
		if ( gameLocal.entities[ i ] ) {
			idPlayer *player = static_cast< idPlayer* >( gameLocal.entities[i] );
			player->SetLevelTrigger( spawnArgs.GetString( "levelName" ), spawnArgs.GetString( "triggerName" ) );
		}
	}
}


/*
===============================================================================

idTarget_EnableStamina

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_EnableStamina )
EVENT( EV_Activate,	idTarget_EnableStamina::Event_Activate )
END_CLASS

/*
================
idTarget_EnableStamina::Event_Activate
================
*/
void idTarget_EnableStamina::Event_Activate( idEntity *activator ) {
	for( int i = 0; i < gameLocal.numClients; i++ ) {
		if ( gameLocal.entities[ i ] ) {
			idPlayer *player = static_cast< idPlayer* >( gameLocal.entities[i] );
			if ( spawnArgs.GetBool( "enable" ) ) {
				pm_stamina.SetFloat( player->spawnArgs.GetFloat( "pm_stamina" ) );
			} else {
				pm_stamina.SetFloat( 0.0f );
			}
		}
	}
}

/*
===============================================================================

idTarget_FadeSoundClass

===============================================================================
*/

const idEventDef EV_RestoreVolume( "<RestoreVolume>" );
CLASS_DECLARATION( idTarget, idTarget_FadeSoundClass )
EVENT( EV_Activate,	idTarget_FadeSoundClass::Event_Activate )
EVENT( EV_RestoreVolume, idTarget_FadeSoundClass::Event_RestoreVolume )
END_CLASS

/*
================
idTarget_FadeSoundClass::Event_Activate
================
*/
void idTarget_FadeSoundClass::Event_Activate( idEntity *activator ) {
	float fadeTime = spawnArgs.GetFloat( "fadeTime" );
	float fadeDB = spawnArgs.GetFloat( "fadeDB" );
	float fadeDuration = spawnArgs.GetFloat( "fadeDuration" );
	int fadeClass = spawnArgs.GetInt( "fadeClass" );
	// start any sound fading now
	if ( fadeTime ) {
		soundSystem->FadeSoundClasses( SOUNDWORLD_GAME, fadeClass, spawnArgs.GetBool( "fadeIn" ) ? fadeDB : 0.0f - fadeDB, fadeTime );
		if ( fadeDuration ) {
			PostEventSec( &EV_RestoreVolume, fadeDuration );
		}
	}
}

/*
================
idTarget_FadeSoundClass::Event_RestoreVolume
================
*/
void idTarget_FadeSoundClass::Event_RestoreVolume() {
	float fadeTime = spawnArgs.GetFloat( "fadeTime" );
	float fadeDB = spawnArgs.GetFloat( "fadeDB" );
//	int fadeClass = spawnArgs.GetInt( "fadeClass" );
	// restore volume
	soundSystem->FadeSoundClasses( SOUNDWORLD_GAME, 0, fadeDB, fadeTime );
}

