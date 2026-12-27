// Copyright (C) 2026 DarkMatter Productions

#include "../../Game_local.h"
#include "../gamesys/Timer.h"
#include "../../Projectile.h"
#include "GroundDroid.h"
#include "Motor.inl"
#include "DroidPain.h"
#include "DroidDeath.h"
#include "DroidPose.h"
#include "../OutcastRandom.h"

CLASS_DECLARATION( jkxNPC, jkxGroundDroid )
END_CLASS

bool jkxGroundDroid::Astromech( ) const {
	const char *kind = spawnArgs.GetString( "npc_class" );
	return !gameLocal.isMultiplayer && ( !idStr::Icmp( kind, "r2d2" ) || !idStr::Icmp( kind, "r5d2" ) );
}

void jkxGroundDroid::Spawn( ) {
	if ( Astromech( ) ) {
		combat.fl.ignoreEnemies = true;
		allowEyeFocus			= false;
	}
}

void jkxGroundDroid::OnDeath( ) {
	jkxNPC::OnDeath( );
	if ( !Astromech( ) ) {
		return;
	}
	ClearRemoteCommand( );
	UpdateMotor( false );
	fl.usable = false;
	physicsObj.SetContents( 0 );
	physicsObj.DisableClip( );
	const idVec3 origin = jkx::OutcastActorOrigin( *this ) + idVec3( 0, 0, jkx::DroidDeathOffset( false ) );
	gameLocal.PlayEffect( spawnArgs, "fx_death", origin, idVec3( 0, 0, 1 ).ToMat3( ) );
	int duration = 0;
	StartSound( "snd_death", SND_CHANNEL_ANY, 0, false, &duration );
	Hide( );
	PostEventMS( &EV_Remove, Max( 1000, duration ) );
}

bool jkxGroundDroid::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( jkx::IgnoreDroidPainSP( AcademyBehavior( ), spawnArgs.GetBool( "ignore_pain" ) ) ) {
		return false;
	}
	viewAxis = idAngles( 0, spawnArgs.GetFloat( "lastPathYaw" ), 0 ).ToMat3( );
	UpdateVisuals( );
	if ( Astromech( ) && health > 0 ) {
		const char	 *name		 = painDamageName ? painDamageName : "";
		const idDict *definition = *name ? gameLocal.FindEntityDefDict( name, false ) : NULL;
		const bool	  demp		 = definition && definition->GetBool( "demp" );
		// The mechanical reaction rolls NPC_GetPainChance before the separate weapon-specific flinch.
		const float chance = jk2::NPCPainChance(
			jk2::painSource_t::ORDINARY, false, false, false, !GetEnemy( ), 0, g_skill.GetInteger( ), health,
			spawnArgs.GetInt( "max_health", spawnArgs.GetString( "health" ) ), damage );
		const bool passed = !demp && jk2::RandomFloat( gameLocal.random, 0.0f, 1.0f ) < chance;
		const bool r2	  = !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "r2d2" );
		const int  flags  = spawnArgs.GetInt( "source_spawnflags", spawnArgs.GetString( "spawnflags" ) );
		switch ( jkx::DroidPain( demp, passed, health, flags, spawnArgs.GetBool( "spinning" ), r2 ) ) {
			case jkx::droidPain_t::Head: {
				const char *skin = spawnArgs.GetString( "skin_headless" );
				if ( *skin ) {
					SetSkin( declManager->FindSkin( skin, false ) );
				}
				gameLocal.PlayEffect( spawnArgs, "fx_head", jkx::OutcastActorOrigin( *this ),
									  idVec3( 0, 0, 1 ).ToMat3( ) );
				HideDroidHead( );
				spawnArgs.SetInt( "shockedUntil", jkx::DroidShockDeadline( gameLocal.time ) );
				spawnArgs.SetInt( "droidsmoketotal", gameLocal.time + 5000 );
				spawnArgs.SetInt( "droidspark", gameLocal.time + 100 );
				spawnArgs.SetBool( "spinning", true );
				break;
			}
			case jkx::droidPain_t::Spin: {
				const char *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
				const int clip = animator.GetAnim( !idStr::Icmp( legs, "BOTH_STAND2" ) ? "BOTH_PAIN1" : "BOTH_PAIN2" );
				if ( clip ) {
					animator.PlayAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, 0 );
					spawnArgs.SetInt( "droidPainEnd", gameLocal.time + animator.AnimLength( clip ) );
				}
				spawnArgs.SetInt( "roam", gameLocal.time + DecisionDelay( 1000, 2000 ) );
				spawnArgs.SetBool( "spinning", true );
				break;
			}
			case jkx::droidPain_t::None:
				break;
		}
	}
	// The separate NPC_Pain call still handles the attacker and the
	// pain script, even after losing the head.
	return jkxNPC::Pain( inflictor, attacker, damage, dir, location );
}

void jkxGroundDroid::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &direction,
							 const char *damageDefName, float damageScale, int location ) {
	const idDict *damage = gameLocal.FindEntityDefDict( damageDefName, false );
	if ( damage && damage->GetBool( "demp" ) &&
		 jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::TITLE_UNSET ) {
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
	if ( !gameLocal.isMultiplayer && attacker && attacker != this && attacker->IsType( idActor::Type ) &&
		 !attacker->fl.notarget && !spawnArgs.GetBool( "ignore_pain" ) && !spawnArgs.GetBool( "locked_enemy" ) &&
		 ( !enemy.ent || enemy.ent->health <= 0 ) ) {
		SetEnemy( attacker );
	}
	jkxNPC::ActivatePainBehavior( attacker );
}

// Raven's Outcast NPC_BehaviorSet_Droid delegates every other order to the default NPC.
bool jkxGroundDroid::UsesDroidBehavior( ) const {
	const char *order = spawnArgs.GetString( "behavior", "bs_default" );
	return !gameLocal.isMultiplayer && !aifl.dead && !CinematicOwnsBehavior( ) && !ForcedMarch( ) &&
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
	const bool patrol = spawnArgs.GetBool( "look_for_enemies", "1" );
	yaw += idMath::Sin( gameLocal.time * 0.5f ) * jkx::DroidWeave( patrol, spawnArgs.GetFloat( "patrol_weave" ) );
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
							   spawnArgs.GetString( running ? "run_speed" : "walk_speed",
													spawnArgs.GetString( running ? "runSpeed" : "walkSpeed" ) ) );
}

void jkxGroundDroid::UpdateMotor( bool moving ) {
	if ( jkx::UpdateMotorLoop( *this, moving ) && moving && DebugActions( ) ) {
		gameLocal.Printf( "%s_MOTOR actor=%s playing=1\n", Astromech( ) ? "DROID" : "MOUSE", GetName( ) );
	}
}

void jkxGroundDroid::DroidChatter( ) {
	// Both OpenJK campaigns use AUTO. A bundled shader can choose its own
	// variation, while numbered declarations also serve NPC use responses.
	const char *key = "snd_chatter";
	if ( spawnArgs.FindKey( "snd_chatter1" ) ) {
		const char *kind  = spawnArgs.GetString( "npc_class" );
		const int	count = jkx::DroidChatterCount( !idStr::Icmp( kind, "r5d2" ), !idStr::Icmp( kind, "gonk" ) );
		key				  = va( "snd_chatter%d", DecisionDelay( 1, count ) );
	}
	if ( StartSound( key, SND_CHANNEL_ANY, 0, false, NULL ) && DebugActions( ) ) {
		gameLocal.Printf( "DROID_PATROL_SOUND actor=%s\n", GetName( ) );
	}
	spawnArgs.SetInt( "patrolNoise", gameLocal.time + DecisionDelay( 2000, 4000 ) );
}

void jkxGroundDroid::UpdateDroidPose( bool spinning ) {
	const int  now	  = gameLocal.time;
	const bool patrol = spawnArgs.GetBool( "look_for_enemies", "1" );
	const char *kind   = spawnArgs.GetString( "npc_class" );
	if ( jkx::DroidEyeMoves( false, !idStr::Icmp( kind, "gonk" ), !idStr::Icmp( kind, "r5d2" ), !spinning && patrol,
							 !spinning && !patrol ) &&
		 jkx::TimerDone( spawnArgs, "eyeDelay", now ) ) {
		MoveDroidEye( );
	}
	if ( !Astromech( ) || ( !spinning && !patrol ) || now < spawnArgs.GetInt( "droidPainEnd" ) ) {
		return;
	}
	const char *turn = jkx::DroidTurn( idMath::AngleNormalize180( move.current_yaw - move.ideal_yaw ) );
	const int	clip = animator.GetAnim( turn );
	if ( clip && animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) != clip ) {
		animator.CycleAnim( ANIMCHANNEL_ALL, clip, now, 0 );
	}
}

void jkxGroundDroid::SpinDroid( ) {
	const int  now		= gameLocal.time;
	const bool headless = spawnArgs.GetBool( "headOff" );
	// A temporary spin expires with roam. Once the head is lost roam
	// instead picks a new heading, and smoke alone expires after five seconds.
	if ( now >= spawnArgs.GetInt( "droidSpinCheck" ) ) {
		spawnArgs.SetInt( "droidSpinCheck", now + 100 );
		if ( headless ) {
			const idVec3 origin = jkx::OutcastActorOrigin( *this );
			const idMat3 axis	= idVec3( 0, 0, 1 ).ToMat3( );
			if ( jkx::TimerDone( spawnArgs, "smoke", now ) && !jkx::TimerDone( spawnArgs, "droidsmoketotal", now ) ) {
				spawnArgs.SetInt( "smoke", now + 100 );
				gameLocal.PlayEffect( spawnArgs, "fx_smoke", origin, axis );
			}
			if ( jkx::TimerDone( spawnArgs, "droidspark", now ) ) {
				spawnArgs.SetInt( "droidspark", now + DecisionDelay( 100, 500 ) );
				gameLocal.PlayEffect( spawnArgs, "fx_sparks", origin, axis );
			}
			spawnArgs.SetInt( "droidForward", DecisionDelay( -64, 64 ) );
			if ( jkx::TimerDone( spawnArgs, "roam", now ) ) {
				spawnArgs.SetInt( "roam", now + DecisionDelay( 250, 1000 ) );
				move.ideal_yaw = DecisionDelay( 0, 360 );
			}
		} else if ( jkx::TimerDone( spawnArgs, "roam", now ) ) {
			// Droid_Spin still owns NPC_UpdateAngles on this command.
			// Resume patrol or run only on the following decision.
			spawnArgs.Delete( "spinning" );
			spawnArgs.Delete( "droidSpinCheck" );
		} else {
			move.ideal_yaw = idMath::AngleNormalize360( move.ideal_yaw + 40 );
		}
	}
	const float step = ( 60 + 3 * spawnArgs.GetFloat( "turn_rate", "60" ) ) * MS2SEC( gameLocal.msec );
	move.current_yaw +=
		idMath::ClampFloat( -step, step, idMath::AngleNormalize180( move.ideal_yaw - move.current_yaw ) );
	viewAxis			= idAngles( 0, move.current_yaw, 0 ).ToMat3( );
	const float forward = headless ? spawnArgs.GetInt( "droidForward" ) / 127.0f : 0;
	const float	 speed	 = GroundSpeed( true );
	const idVec3 command = HasForcedMoveSP( ) ? DirectCommandSP( int( forward * 127 ), 0, speed, false )
											  : viewAxis[ 0 ] * ( forward * speed );
	physicsObj.SetDelta( command * MS2SEC( gameLocal.msec ) );
	UpdateMotor( command.LengthSqr( ) != 0 );
	idAnimatedEntity::Think( );
	TouchTriggers( );
}

void jkxGroundDroid::Think( ) {
	if ( health > 0 && spawnArgs.FindKey( "remoteForward" ) && !spawnArgs.GetBool( "icarus_frozen" ) ) {
		const float forward = spawnArgs.GetFloat( "remoteForward" );
		const bool	running = spawnArgs.GetBool( "remoteRunning" );
		const float speed	= GroundSpeed( running );
		const idVec3 command = HasForcedMoveSP( ) ? DirectCommandSP( int( forward * 127 ), 0, speed, !running )
												  : viewAxis[ 0 ] * ( forward * speed );
		const bool	 moving	 = command.LengthSqr( ) != 0;
		if ( Astromech( ) ) {
			UpdateMotor( moving );
		}
		const char *clip =
			command * viewAxis[ 0 ] < 0.0f ? "LEGS_WALKBACK1" : ( !moving ? "idle" : ( running ? "run" : "walk" ) );
		const int animation = animator.GetAnim( clip );
		if ( animation && animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimNum( ) != animation ) {
			animator.CycleAnim( ANIMCHANNEL_LEGS, animation, gameLocal.time, 100 );
		}
		physicsObj.SetDelta( command * MS2SEC( gameLocal.msec ) );
		idAnimatedEntity::Think( );
		TouchTriggers( );
		move.lastMoveTime = gameLocal.time;
		if ( gameLocal.time >= spawnArgs.GetInt( "remoteNoiseCheck" ) ) {
			spawnArgs.SetInt( "remoteNoiseCheck", gameLocal.time + 50 );
			if ( jkx::TimerDone( spawnArgs, "patrolNoise", gameLocal.time ) && !gameLocal.random.RandomInt( 21 ) ) {
				DroidChatter( );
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
	const bool astromech = Astromech( );
	if ( UsesDroidBehavior( ) && !aifl.scripted && !IsFrozenSolid( ) ) {
		const bool spinning = astromech && spawnArgs.GetBool( "spinning" );
		UpdateDroidPose( spinning );
		if ( spinning ) {
			SpinDroid( );
			return;
		}
	}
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
		 jkx::TimerDone( spawnArgs, "patrolNoise", gameLocal.time ) ) {
		DroidChatter( );
	}
	jkxNPC::ThinkNPC( );
	if ( astromech && health > 0 ) {
		UpdateMotor( move.fl.moving && !IsFrozenSolid( ) );
	}
}

void jkxGroundDroid::ApplyScriptMoveSpeed( idVec3 &delta ) const {
	// NPC_BehaviorSet_Droid delegates BS_WANDER and BS_SEARCH to ordinary
	// waypoint steering. Those legs have no goal entity, and a static mouse
	// has no animation displacement to carry it along the selected path.
	const bool waypoint = !gameLocal.isMultiplayer && move.fl.moving && move.moveCommand == MOVE_TO_POSITION &&
						  spawnArgs.FindKey( "searchGoal" ) && !aifl.scripted && !IsFrozenSolid( ) &&
						  !CinematicOwnsBehavior( ) && !ForcedMarch( );
	if ( ( !waypoint && !UsesDroidBehavior( ) ) || !CanMove( ) ) {
		jkxNPC::ApplyScriptMoveSpeed( delta );
		return;
	}
	const bool patrol = spawnArgs.GetBool( "look_for_enemies", "1" );
	const bool goal	  = waypoint || ( move.fl.moving && move.goalEntity );
	if ( !goal && ( patrol || aifl.scripted ) ) {
		jkxNPC::ApplyScriptMoveSpeed( delta );
		return;
	}
	const idVec3 &gravity	= physicsObj.GetGravityNormal( );
	idVec3		  direction = goal ? move.seekPos - physicsObj.GetOrigin( ) : viewAxis[ 0 ];
	direction -= gravity * ( direction * gravity );
	direction.Normalize( );
	const bool	running		 = waypoint ? !move.fl.noRun && ( move.fl.noWalk || move.fl.running ) : !patrol;
	const float speed		 = GroundSpeed( running );
	const float commandScale = goal ? 1.0f : 64.0f / 127.0f;
	delta = gravity * ( delta * gravity ) + direction * ( speed * commandScale * MS2SEC( gameLocal.msec ) );
}
