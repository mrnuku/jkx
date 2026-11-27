// Copyright (C) 2026 DarkMatter Productions

#include "../../Game_local.h"
#include "../../Projectile.h"
#include "GroundDroid.h"

CLASS_DECLARATION( jkxNPC, jkxGroundDroid )
END_CLASS

// Outcast G_Damage doubles both DEMP2 modes against Gonk, Mouse and the astromechs.
void jkxGroundDroid::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &direction,
							 const char *damageDefName, float damageScale, int location ) {
	const idDict *damage = gameLocal.FindEntityDefDict( damageDefName, false );
	if ( damage && damage->GetBool( "demp" ) ) {
		damageScale *= 2.0f;
	}
	if ( damage && damage->GetBool( "electrocute" ) ) {
		spawnArgs.SetInt( "shockedUntil", gameLocal.time + 4000 );
	} else if ( inflictor && inflictor->IsType( idProjectile::Type ) &&
				!idStr::Icmp( inflictor->spawnArgs.GetString( "def_damage" ), damageDefName ) &&
				spawnArgs.GetInt( "shockedUntil" ) < gameLocal.time + 100 ) {
		spawnArgs.SetInt( "shockedUntil", gameLocal.time + 450 );
	}
	jkxNPC::Damage( inflictor, attacker, direction, damageDefName, damageScale, location );
}

// NPC_CheckAttacker remembers the first attacker even when the droid does not hunt.
void jkxGroundDroid::ActivatePainBehavior( idEntity *attacker ) {
	if ( attacker && attacker != this && attacker->IsType( idActor::Type ) && !attacker->fl.notarget &&
		 !spawnArgs.GetBool( "ignore_pain" ) && !spawnArgs.GetBool( "locked_enemy" ) &&
		 ( !enemy.ent || enemy.ent->health <= 0 ) ) {
		SetEnemy( attacker );
	}
	jkxNPC::ActivatePainBehavior( attacker );
}

// Raven's Outcast NPC_BehaviorSet_Droid delegates every other order to the default NPC.
bool jkxGroundDroid::UsesDroidBehavior( ) const {
	const char *order = spawnArgs.GetString( "behavior", "bs_default" );
	return !aifl.dead && !CinematicOwnsBehavior( ) && !ForcedMarch( ) &&
		   ( !idStr::Icmp( order, "bs_default" ) || !idStr::Icmp( order, "bs_stand_guard" ) ||
			 !idStr::Icmp( order, "bs_patrol" ) );
}

bool jkxGroundDroid::CheckActions( ) {
	return !UsesDroidBehavior( ) && jkxNPC::CheckActions( );
}

bool jkxGroundDroid::DirectionalTurnToward( const idVec3 &position ) {
	if ( !UsesDroidBehavior( ) || !move.goalEntity ) {
		return jkxNPC::DirectionalTurnToward( position );
	}
	float yaw = ( position - physicsObj.GetOrigin( ) ).ToYaw( );
	spawnArgs.SetFloat( "lastPathYaw", yaw );
	spawnArgs.SetFloat( "lastPathDistance",
						( move.goalEntity->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ).Length( ) );
	if ( !spawnArgs.GetBool( "look_for_enemies", "1" ) ) {
		yaw += idMath::Sin( gameLocal.time * 0.5f ) * 5.0f;
	} else {
		yaw += idMath::Sin( gameLocal.time * 0.5f ) * spawnArgs.GetFloat( "patrol_weave" );
	}
	move.idealDirection = MOVEDIR_FORWARD;
	return TurnToward( yaw );
}

bool jkxGroundDroid::UpdateRunStatus( ) {
	if ( UsesDroidBehavior( ) ) {
		move.fl.idealRunning = !spawnArgs.GetBool( "look_for_enemies", "1" );
		return move.fl.idealRunning != move.fl.running;
	}
	return jkxNPC::UpdateRunStatus( );
}

float jkxGroundDroid::GroundSpeed( bool running ) const {
	return spawnArgs.GetFloat( running ? "script_run_speed" : "script_walk_speed",
							   spawnArgs.GetString( running ? "runSpeed" : "walkSpeed" ) );
}

void jkxGroundDroid::Think( ) {
	if ( spawnArgs.FindKey( "shockedUntil" ) ) {
		const int		  remaining = spawnArgs.GetInt( "shockedUntil" ) - gameLocal.time;
		const idMaterial *overlay	= NULL;
		if ( remaining <= 0 ) {
			spawnArgs.Delete( "shockedUntil" );
		} else if ( gameLocal.random.RandomFloat( ) > 0.4f ) {
			const char *material = gameLocal.random.RandomInt( 2 ) ? "jk2/electric" : "jk2/fullbodyelectric2";
			overlay				 = declManager->FindMaterial( material );
			if ( gameLocal.random.RandomFloat( ) > 0.9f ) {
				StartSound( "snd_shocked", SND_CHANNEL_ANY, 0, false, NULL );
			}
		}
		const float deadline = MS2SEC( spawnArgs.GetInt( "shockedUntil" ) );
		if ( renderEntity.overlayShader != overlay || renderEntity.shaderParms[ 11 ] != deadline ) {
			renderEntity.overlayShader	   = overlay;
			renderEntity.shaderParms[ 11 ] = deadline;
			UpdateVisuals( );
		}
	}
	if ( health > 0 && spawnArgs.FindKey( "remoteForward" ) ) {
		const float forward = spawnArgs.GetFloat( "remoteForward" );
		const bool	running = spawnArgs.GetBool( "remoteRunning" );
		const float speed	= GroundSpeed( running );
		const char *clip =
			forward < 0.0f ? "LEGS_WALKBACK1" : ( forward == 0.0f ? "idle" : ( running ? "run" : "walk" ) );
		const int animation = animator.GetAnim( clip );
		if ( animation && animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimNum( ) != animation ) {
			animator.CycleAnim( ANIMCHANNEL_LEGS, animation, gameLocal.time, 100 );
		}
		physicsObj.SetDelta( viewAxis[ 0 ] * ( forward * speed * MS2SEC( gameLocal.msec ) ) );
		idAnimatedEntity::Think( );
		TouchTriggers( );
		move.lastMoveTime = gameLocal.time;
		if ( gameLocal.time >= spawnArgs.GetInt( "remoteNoiseCheck" ) ) {
			spawnArgs.SetInt( "remoteNoiseCheck", gameLocal.time + 50 );
			if ( gameLocal.time >= spawnArgs.GetInt( "patrolNoise" ) && !gameLocal.random.RandomInt( 21 ) ) {
				StartSound( "snd_chatter", SND_CHANNEL_ANY, 0, false, NULL );
				spawnArgs.SetInt( "patrolNoise", gameLocal.time + 2000 + gameLocal.random.RandomInt( 2001 ) );
			}
		}
		return;
	}
	jkxNPC::Think( );
}

void jkxGroundDroid::SetRemoteCommand( float yaw, float forward, bool run ) {
	renderEntity.suppressSurfaceInViewID = entityNumber + 1;
	move.current_yaw					 = yaw;
	viewAxis							 = idAngles( 0.0f, yaw, 0.0f ).ToMat3( );
	spawnArgs.SetFloat( "remoteForward", forward );
	spawnArgs.SetBool( "remoteRunning", run );
	UpdateVisuals( );
}

void jkxGroundDroid::ClearRemoteCommand( ) {
	if ( spawnArgs.FindKey( "remoteForward" ) ) {
		spawnArgs.SetFloat( "lastPathYaw", move.current_yaw );
		move.ideal_yaw = move.current_yaw;
	}
	renderEntity.suppressSurfaceInViewID = 0;
	UpdateVisuals( );
	spawnArgs.Delete( "remoteForward" );
	spawnArgs.Delete( "remoteRunning" );
	spawnArgs.Delete( "remoteNoiseCheck" );
	physicsObj.SetDelta( vec3_origin );
}

void jkxGroundDroid::ThinkNPC( ) {
	// Droid_Run supplies forwardmove=64 even when UpdateGoal finds no destination.
	// Use a direct SDK move so idle legs enter locomotion and collision still owns the step.
	const bool forward = UsesDroidBehavior( ) && !spawnArgs.GetBool( "look_for_enemies", "1" ) && !aifl.scripted &&
						 !move.goalEntity && !IsFrozenSolid( ) && CanMove( );
	if ( spawnArgs.GetBool( "droidForwardMove" ) && ( !forward || !move.fl.moving ) ) {
		if ( !forward && !move.goalEntity && move.moveCommand == MOVE_TO_POSITION_DIRECT ) {
			StopMove( MOVE_STATUS_DONE );
		}
		spawnArgs.Delete( "droidForwardMove" );
	}
	if ( forward && !move.fl.moving ) {
		const idBounds &bounds		= physicsObj.GetBounds( );
		const float		stride		= bounds[ 1 ].x - bounds[ 0 ].x;
		const idVec3	destination = physicsObj.GetOrigin( ) + viewAxis[ 0 ] * stride;
		if ( StartMove( MOVE_TO_POSITION_DIRECT, destination, 0, NULL, NULL, 0 ) ) {
			spawnArgs.SetBool( "droidForwardMove", true );
		}
	}
	if ( UsesDroidBehavior( ) && move.fl.moving && move.goalEntity && spawnArgs.GetBool( "look_for_enemies", "1" ) &&
		 gameLocal.time >= spawnArgs.GetInt( "patrolNoise" ) ) {
		if ( StartSound( "snd_chatter", SND_CHANNEL_ANY, 0, false, NULL ) && DebugActions( ) ) {
			gameLocal.Printf( "DROID_PATROL_SOUND actor=%s\n", GetName( ) );
		}
		spawnArgs.SetInt( "patrolNoise", gameLocal.time + 2000 + gameLocal.random.RandomInt( 2001 ) );
	}
	jkxNPC::ThinkNPC( );
}

void jkxGroundDroid::ApplyScriptMoveSpeed( idVec3 &delta ) const {
	if ( !UsesDroidBehavior( ) || !CanMove( ) ) {
		jkxNPC::ApplyScriptMoveSpeed( delta );
		return;
	}
	const bool patrol = spawnArgs.GetBool( "look_for_enemies", "1" );
	const bool goal	  = move.fl.moving && move.goalEntity;
	if ( !goal && ( patrol || aifl.scripted ) ) {
		jkxNPC::ApplyScriptMoveSpeed( delta );
		return;
	}
	const idVec3 &gravity	= physicsObj.GetGravityNormal( );
	idVec3		  direction = goal ? move.seekPos - physicsObj.GetOrigin( ) : viewAxis[ 0 ];
	direction -= gravity * ( direction * gravity );
	direction.Normalize( );
	const float speed		 = GroundSpeed( !patrol );
	const float commandScale = goal ? 1.0f : 64.0f / 127.0f;
	delta = gravity * ( delta * gravity ) + direction * ( speed * commandScale * MS2SEC( gameLocal.msec ) );
}
