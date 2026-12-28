// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "MouseDroid.h"
#include "DroidPain.h"
#include "DroidDeath.h"
#include "../gamesys/Timer.h"
#include "../weapon/SaberBlade.h"
#include "../OutcastRandom.h"

CLASS_DECLARATION( jkxGroundDroid, jkxMouseDroid )
EVENT( EV_Touch, jkxMouseDroid::Event_Touch )
END_CLASS

// The mouse lower.md3 contains one pose and no skeletal locomotion channels.
CLASS_STATES_DECLARATION( jkxMouseDroid )
STATE( "Torso_Idle", jkxMouseDroid::State_StaticPose )
STATE( "Legs_Idle", jkxMouseDroid::State_StaticPose )
STATE( "Legs_Move", jkxMouseDroid::State_StaticPose )
END_CLASS_STATES

stateResult_t jkxMouseDroid::State_StaticPose( const stateParms_t &parms ) {
	move.fl.allowAnimMove = true;
	return SRESULT_WAIT;
}

void jkxMouseDroid::Spawn( ) {
	spawnArgs.Set( "npc_class", "mouse" );
	if ( !gameLocal.isMultiplayer ) {
		physicsObj.SetMaxStepHeight( 8.0f );
		combat.fl.ignoreEnemies = true;
	}
	fl.notarget	  = true;
	allowJointMod = false;
	allowEyeFocus = false;
}

void jkxMouseDroid::Think( ) {
	if ( gameLocal.isMultiplayer ) {
		jkxNPC::Think( );
		return;
	}
	const bool backing	= spawnArgs.GetBool( "backingUp" ) || spawnArgs.GetInt( "retreatMsec" ) > 0;
	const bool spinning = spawnArgs.GetBool( "spinning" );
	jkxGroundDroid::Think( );
	if ( health <= 0 ) {
		return;
	}
	// G_CheckMovingLoopingSounds follows commanded movement even against an obstruction.
	const bool moving = spawnArgs.FindKey( "remoteForward" ) ? spawnArgs.GetFloat( "remoteForward" ) != 0.0f
															 : !spinning && ( backing || move.fl.moving );
	UpdateMotor( moving );
}

// AI_Droid.cpp: pain clears SCF_LOOK_FOR_ENEMIES and the next Droid_Run consumes BACKINGUP.
bool jkxMouseDroid::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( gameLocal.isMultiplayer ) {
		return jkxNPC::Pain( inflictor, attacker, damage, dir, location );
	}
	if ( jkx::IgnoreDroidPainSP( AcademyBehavior( ), spawnArgs.GetBool( "ignore_pain" ) ) ) {
		return false;
	}
	spawnArgs.SetBool( "look_for_enemies", false );
	spawnArgs.Delete( "spinning" );
	spawnArgs.Delete( "retreatMsec" );
	spawnArgs.SetBool( "backingUp", true );
	// NPC_Droid_Pain copies the navigation angles to s.angles. It leaves the command's desired yaw intact.
	viewAxis = idAngles( 0.0f, spawnArgs.GetFloat( "lastPathYaw" ), 0.0f ).ToMat3( );
	UpdateVisuals( );
	// Choose before NPC_CheckAttacker can acquire the first attacker.
	const bool eligible =
		attacker && attacker != this && health > 0 && damage != -1 && !spawnArgs.GetBool( "ignore_pain" );
	const float chance = jk2::NPCPainChance( painSource, attacker && jkx::HasEquippedSaber( *attacker ), false, false,
											 !GetEnemy( ), jk2::RANK_CIVILIAN, g_skill.GetInteger( ), health,
											 spawnArgs.GetInt( "health", "10" ), damage );
	const bool	emit   = eligible && jk2::RandomInteger( gameLocal.random, 32768 ) / 32768.0f < chance;
	// This single-pose model has no native flinch. Its selected EV_PAIN owns the sound.
	const bool pain = ReactToHit( inflictor, attacker, damage, dir, location, false );
	if ( damage == 0 && attacker && attacker != this && health > 0 ) {
		ActivatePainBehavior( attacker );
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "MOUSE_PAIN actor=%s source=%d chance=%.5f event=%d\n", GetName( ), int( painSource ), chance,
						  emit );
	}
	if ( emit ) {
		PlayPainSound( damage );
	}
	return pain;
}

void jkxMouseDroid::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
							float damageScale, int location ) {
	if ( gameLocal.isMultiplayer ) {
		jkxNPC::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
		return;
	}
	const idDict		   *damage	 = gameLocal.FindEntityDefDict( damageDefName, false );
	const int				before	 = health;
	const jk2::painSource_t previous = painSource;
	painSource						 = ClassifyPainSource( damageDefName );
	jkxGroundDroid::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
	painSource = previous;
	if ( health > 0 && health < before && damage && damage->GetBool( "demp" ) &&
		 !jkx::IgnoreDroidPainSP( AcademyBehavior( ), spawnArgs.GetBool( "ignore_pain" ) ) ) {
		spawnArgs.Delete( "backingUp" );
		spawnArgs.SetBool( "spinning", true );
		spawnArgs.SetInt( "shockedUntil", jkx::DroidShockDeadline( gameLocal.time ) );
	}
}

void jkxMouseDroid::ThinkNPC( ) {
	if ( gameLocal.isMultiplayer ) {
		jkxNPC::ThinkNPC( );
		return;
	}
	if ( UsesDroidBehavior( ) && !IsFrozenSolid( ) && !aifl.scripted &&
		 ( spawnArgs.GetBool( "backingUp" ) || spawnArgs.GetBool( "spinning" ) ||
		   spawnArgs.GetInt( "retreatMsec" ) > 0 ) ) {
		if ( spawnArgs.GetBool( "spinning" ) ) {
			// The normal mouse has no roam timer. Droid_Spin ends on this decision.
			spawnArgs.Delete( "spinning" );
			spawnArgs.Delete( "retreatMsec" );
			physicsObj.SetDelta( HasForcedMoveSP( )
									 ? DirectCommandSP( 0, 0, GroundSpeed( true ), false ) * MS2SEC( gameLocal.msec )
									 : vec3_origin );
			idAnimatedEntity::Think( );
			TouchTriggers( );
			if ( DebugActions( ) ) {
				gameLocal.Printf( "MOUSE_REACTION actor=%s state=spin\n", GetName( ) );
			}
			return;
		}
		int remaining = spawnArgs.GetInt( "retreatMsec" );
		// Raven's Droid_Run clears the backing state as it issues the reverse command.
		// Only the command duration carries over, or the droid would keep backing up.
		if ( remaining == 0 ) {
			if ( jkx::TimerDone( spawnArgs, "eyeDelay", gameLocal.time ) ) {
				MoveDroidEye( );
			}
			remaining = 100; // NPC_Think decides once per FRAMETIME and reuses the command halfway through.
			spawnArgs.Delete( "backingUp" );
			TurnToward( move.ideal_yaw + 5.0f );
			if ( DebugActions( ) ) {
				gameLocal.Printf( "MOUSE_REACTION actor=%s state=backing path=%.2f desired=%.2f\n", GetName( ),
								  spawnArgs.GetFloat( "lastPathYaw" ), move.ideal_yaw );
			}
		}
		idVec3 delta = vec3_origin;
		int	   frame = Min( gameLocal.msec, remaining );
		while ( frame > 0 ) {
			if ( remaining % 50 == 0 ) {
				// Outcast NPC_UpdateAngles and PM_WalkMove for the two 50 ms user commands.
				const float turn  = ( 60.0f + 3.0f * spawnArgs.GetFloat( "turn_rate" ) ) * 0.05f;
				const float error = idMath::AngleNormalize180( move.ideal_yaw - move.current_yaw );
				move.current_yaw += idMath::ClampFloat( -turn, turn, error );
				viewAxis		= idAngles( 0.0f, move.current_yaw, 0.0f ).ToMat3( );
				idVec3 velocity = physicsObj.GetLinearVelocity( );
				velocity -= physicsObj.GetGravityNormal( ) * ( velocity * physicsObj.GetGravityNormal( ) );
				const float speed = velocity.Normalize( );
				velocity *= Max( 0.0f, speed - Max( 100.0f, speed ) * 6.0f * 0.05f );
				// ClientThink slows approaching NPCs, suppresses movement into sharp turns,
				// and applies the backward penalty only while grounded and running.
				const float distance	  = spawnArgs.GetFloat( "lastPathDistance" );
				const float previousSpeed = remaining == 100 ? speed : spawnArgs.GetFloat( "retreatCommandSpeed" );
				float		wish		  = GroundSpeed( true );
				if ( previousSpeed >= 80.0f && distance < 128.0f && wish > 16.0f ) {
					wish = Max( 16.0f, idMath::Ceil( wish * distance / 128.0f ) );
				}
				spawnArgs.SetFloat( "retreatCommandSpeed", wish );
				const bool	running	  = wish > GroundSpeed( false );
				const float turnScale = 1.0f - idMath::Fabs( error ) / 180.0f;
				if ( turnScale < 0.75f ) {
					wish = 0.0f;
				} else if ( distance < 100.0f ) {
					wish = idMath::Floor( wish * turnScale );
				}
				idVec3 direction = -viewAxis[ 0 ];
				if ( HasForcedMoveSP( ) ) {
					direction = DirectCommandSP( -127, 0, wish > 0 ? wish : GroundSpeed( true ), !running );
					wish	  = direction.Normalize( );
				} else if ( running && physicsObj.HasGroundContacts( ) ) {
					wish *= 0.75f;
				}
				velocity += direction * idMath::ClampFloat( 0.0f, 12.0f * 0.05f * wish, wish - velocity * direction );
				spawnArgs.SetVector( "retreatVelocity", velocity );
			}
			const int slice = Min( frame, ( remaining - 1 ) % 50 + 1 );
			delta += spawnArgs.GetVector( "retreatVelocity" ) * MS2SEC( slice );
			remaining -= slice;
			frame -= slice;
		}
		spawnArgs.SetInt( "retreatMsec", remaining );
		physicsObj.SetDelta( delta );
		idAnimatedEntity::Think( );
		TouchTriggers( );
		return;
	}
	jkxGroundDroid::ThinkNPC( );
}

void jkxMouseDroid::Event_Touch( idEntity *other, trace_t *trace ) {
	if ( gameLocal.isMultiplayer ) {
		jkxNPC::OnTouch( other, trace );
		return;
	}
	const float walkableNormal = 0.7f;
	if ( other->IsType( idPlayer::Type ) && other->health > 0 && health > 0 && physicsObj.HasGroundContacts( ) &&
		 trace->c.normal * -physicsObj.GetGravityNormal( ) >= walkableNormal ) {
		// JK2 sends a zero-damage pain event for standing on a droid.
		Pain( other, other, 0, vec3_origin, INVALID_JOINT );
	}
}

void jkxMouseDroid::OnDeath( ) {
	if ( gameLocal.isMultiplayer ) {
		jkxNPC::OnDeath( );
		return;
	}
	idAI::OnDeath( );
	ClearRemoteCommand( );
	GetPhysics( )->SetContents( 0 );
	GetPhysics( )->DisableClip( );
	UpdateMotor( false );
	StopSound( SND_CHANNEL_BODY, false );
	const idVec3 center = jkx::OutcastActorOrigin( *this ) + idVec3( 0, 0, jkx::MouseDeathOffset( ) );
	gameLocal.PlayEffect( spawnArgs, "fx_death", center, idVec3( 0, 0, 1 ).ToMat3( ) );
	int soundLength = 0;
	StartSound( "snd_death", SND_CHANNEL_ANY, 0, false, &soundLength );
	Hide( );
	spawnArgs.Delete( "source_script_targetname" );
	spawnArgs.Delete( "source_targetname" );
	const char *target = spawnArgs.GetString( "mouse_respawn_target" );
	if ( target[ 0 ] != '\0' ) {
		ActivateNamedTargets( target, GetName( ), this );
	}
	PostEventMS( &EV_Remove, Max( 1000, soundLength ) );
}
