#include "Remote.h"

// Raven Software, AI_Remote.cpp (both campaigns). Keep the scripted
// practice target separate from the seeker holdable and Imperial Probe.
CLASS_DECLARATION( jkxNPC, jkxRemote )
END_CLASS

void jkxRemote::Spawn( ) {
	if ( gameLocal.world == NULL ||
		 jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::TITLE_UNSET ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	// NPC_Begin only scales an explicit NPC profile health value.
	const int skill = spawnArgs.GetBool( "npc_default_health" ) ? 0 : idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	health			= jkx::ProbeHealth( spawnArgs.GetInt( "health", "100" ), spawnArgs.GetInt( "map_health" ), skill );
	spawnArgs.SetInt( "max_health", health );
	SetMoveType( MOVETYPE_FLY );
}

bool jkxRemote::CheckActions( ) {
	return !DroidFlightOrderSP( spawnArgs ) && jkxNPC::CheckActions( );
}

void jkxRemote::Strafe( idVec3 &velocity ) {
	if ( jkx::ProbeCanStrafe( StrafeDroidSP( *this, viewAxis[ 1 ], velocity, "remote_strafe_at" ) ) ) {
		StartSound( "snd_remote_hiss", SND_CHANNEL_ANY, 0, false, NULL );
	}
}

bool jkxRemote::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction, int location ) {
	// Pain gets a fresh evasive move even during the normal strafe delay.
	idVec3 velocity = physicsObj.GetLinearVelocity( );
	Strafe( velocity );
	physicsObj.SetLinearVelocity( velocity );
	return jkxNPC::Pain( inflictor, attacker, damage, direction, location );
}

void jkxRemote::MaintainHeight( idVec3 &velocity ) {
	velocity.x		   = jkx::ProbeDecay( velocity.x );
	velocity.y		   = jkx::ProbeDecay( velocity.y );
	velocity.z		   = jkx::ProbeGoalDecay( velocity.z, 0 );
	const float height = physicsObj.GetOrigin( ).z;
	if ( enemy.ent ) {
		if ( jkx::TimerDone( spawnArgs, "heightChange", gameLocal.time ) ) {
			spawnArgs.SetInt( "heightChange", gameLocal.time + DecisionDelay( 1000, 3000 ) );
			const idPhysics *other		= enemy.ent->GetPhysics( );
			const float		 bottom		= other->GetBounds( )[ 0 ].z + 24;
			const int		 offset		= DecisionDelay( 0, Max( 0, int( other->GetBounds( )[ 1 ].z - bottom + 8 ) ) );
			const float		 difference = other->GetOrigin( ).z + bottom + offset - height;
			if ( idMath::Fabs( difference ) > 2 ) {
				velocity.z = jkx::RemoteHeightSP( velocity.z, difference, true );
				StartSound( "snd_remote_hiss", SND_CHANNEL_ANY, 0, false, NULL );
			}
		}
		return;
	}
	idEntityPtr<idEntity> previous;
	idEntity			 *goal = move.goalEntity.GetEntity( );
	if ( !goal && previous.SetSpawnId( spawnArgs.GetInt( "lastGoalEntity" ) ) ) {
		goal = previous.GetEntity( );
	}
	if ( goal ) {
		velocity.z = jkx::RemoteHeightSP( velocity.z, goal->GetPhysics( )->GetOrigin( ).z - height, false );
	}
}

void jkxRemote::AdjustFlySpeed( idVec3 &velocity ) {
	if ( move.fl.moving && !enemy.ent && DroidFlightOrderSP( spawnArgs ) ) {
		const bool run = move.fl.noWalk;
		move.speed	   = spawnArgs.GetFloat( run ? "script_run_speed" : "script_walk_speed",
											 spawnArgs.GetString( run ? "runSpeed" : "walkSpeed" ) );
	}
	idAI::AdjustFlySpeed( velocity );
}

void jkxRemote::Hunt( idActor &target, bool visible, float idealSquared, idVec3 &velocity ) {
	if ( visible && gameLocal.time > spawnArgs.GetInt( "remote_strafe_at" ) ) {
		Strafe( velocity );
		return;
	}
	if ( !visible && AcademyBehavior( ) ) {
		MoveToEntity( &target, 12 );
		return;
	}
	idVec3	  direction = jkx::OutcastActorOrigin( target ) - physicsObj.GetOrigin( );
	const int thrust	= jkx::RemoteThrustSP( direction.ToVec2( ).LengthSqr( ), idealSquared, visible,
											   idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ) );
	if ( !thrust || ( !visible && !FlightRouteJK2( target, direction ) ) ) {
		return;
	}
	direction.Normalize( );
	velocity += direction * thrust;
}

void jkxRemote::Fire( idActor &target ) {
	const idVec3 muzzle	   = physicsObj.GetOrigin( );
	idVec3		 direction = jk2::ActorHeadSpot( target ) - muzzle;
	if ( direction.Normalize( ) &&
		 LaunchDroidBoltSP( *this, spawnArgs.GetString( "def_remote_bolt" ), muzzle, direction ) ) {
		// The sound is precached but neither game's Remote_Fire plays it.
		gameLocal.PlayEffect( spawnArgs, "fx_probe_muzzle", muzzle, direction.ToMat3( ) );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "REMOTE_SHOT actor=%s target=%s time=%d\\n", GetName( ), target.GetName( ),
							  gameLocal.time );
		}
	}
}

void jkxRemote::AttackRemote( idActor &target, idVec3 &velocity ) {
	const bool	visible		 = TargetVisibleSP( target, false );
	const bool	chase		 = !spawnArgs.GetBool( "no_enemy_chase" );
	const float idealSquared = 80 * 80 * ( 1.0f + gameLocal.random.RandomFloat( ) );
	if ( ( visible || !chase ) && move.moveCommand == MOVE_TO_ENTITY && move.goalEntity == &target ) {
		StopMove( MOVE_STATUS_DONE );
	}
	if ( jkx::ProbeMayShoot( visible, chase ) && !spawnArgs.GetBool( "no_ranged_fire" ) &&
		 jkx::TimerDone( spawnArgs, "attackDelay", gameLocal.time ) ) {
		spawnArgs.SetInt( "attackDelay", gameLocal.time + DecisionDelay( 500, 3000 ) );
		Fire( target );
	}
	if ( chase ) {
		Hunt( target, visible, idealSquared, velocity );
	}
}

void jkxRemote::ThinkNPC( ) {
	if ( health <= 0 || IsHidden( ) || gameLocal.inCinematic || aifl.scripted || CinematicOwnsBehavior( ) ||
		 ForcedMarch( ) || !DroidFlightOrderSP( spawnArgs ) || IsFrozenSolid( ) ) {
		jkxNPC::ThinkNPC( );
		return;
	}
	if ( CheckDormant( ) ) {
		return;
	}
	if ( gameLocal.time >= spawnArgs.GetInt( "remote_decide_at" ) ) {
		spawnArgs.SetInt( "remote_decide_at", gameLocal.time + 100 );
		if ( enemy.ent && jkx::TimerDone( spawnArgs, "spin", gameLocal.time ) ) {
			spawnArgs.SetInt( "spin", gameLocal.time + DecisionDelay( 250, 1500 ) );
			TurnToward( move.ideal_yaw + DecisionDelay( -200, 200 ) );
		}
		idVec3 velocity = physicsObj.GetLinearVelocity( );
		MaintainHeight( velocity );
		if ( enemy.ent ) {
			idEntity  *previous = GetEnemy( );
			const bool valid	= CheckEnemySP( ) && GetEnemy( ) && GetEnemy( )->IsType( idActor::Type );
			if ( ( !valid || GetEnemy( ) != previous ) && move.moveCommand == MOVE_TO_ENTITY &&
				 move.goalEntity == previous ) {
				StopMove( MOVE_STATUS_DONE );
			}
			if ( valid ) {
				AttackRemote( *static_cast<idActor *>( GetEnemy( ) ), velocity );
			} else {
				MaintainHeight( velocity );
			}
		}
		physicsObj.SetLinearVelocity( velocity );
	}
	// Remote_Patrol and NPC_BSIdle both walk to an active goal. Neither
	// runs the Probe's stealth scan to find an enemy on its own.
	if ( move.fl.moving ) {
		FlyMove( );
		UpdateAnimation( );
		Present( );
	} else {
		const idVec3 origin = physicsObj.GetOrigin( );
		Turn( );
		physicsObj.UseFlyMove( true );
		physicsObj.UseVelocityMove( false );
		physicsObj.SetDelta( vec3_origin );
		idAnimatedEntity::Think( );
		if ( physicsObj.GetOrigin( ) != origin ) {
			TouchTriggers( );
		}
	}
}

void jkxRemote::OnDeath( ) {
	idAI::OnDeath( );
	gameLocal.PlayEffect( spawnArgs, "fx_remote_death", physicsObj.GetOrigin( ), idVec3( 0, 0, 1 ).ToMat3( ) );
	GetPhysics( )->SetContents( 0 );
	Hide( );
	PostEventMS( &EV_Remove, 1000 );
}
