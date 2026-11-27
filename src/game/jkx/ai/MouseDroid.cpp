#include "../../Game_local.h"
#include "MouseDroid.h"

CLASS_DECLARATION( jkxGroundDroid, jkxMouseDroid )
EVENT( EV_Touch, jkxMouseDroid::Event_Touch )
END_CLASS

// The Outcast lower.md3 contains one pose and no skeletal locomotion channels.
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
	physicsObj.SetMaxStepHeight( 8.0f );
	combat.fl.ignoreEnemies = true;
	fl.notarget				= true;
	allowJointMod			= false;
	allowEyeFocus			= false;
}

void jkxMouseDroid::Think( ) {
	const bool backing	= spawnArgs.GetBool( "backingUp" );
	const bool spinning = spawnArgs.GetBool( "spinning" );
	jkxGroundDroid::Think( );
	if ( health <= 0 ) {
		return;
	}
	// G_CheckMovingLoopingSounds follows commanded movement even against an obstruction.
	const bool moving = spawnArgs.FindKey( "remoteForward" ) ? spawnArgs.GetFloat( "remoteForward" ) != 0.0f
															 : !spinning && ( backing || move.fl.moving );
	if ( moving != spawnArgs.GetBool( "motorPlaying" ) ) {
		if ( moving ) {
			if ( StartSound( "snd_motor", SND_CHANNEL_BODY, 0, false, NULL ) && DebugActions( ) ) {
				gameLocal.Printf( "MOUSE_MOTOR actor=%s playing=1\n", GetName( ) );
			}
		} else {
			StopSound( SND_CHANNEL_BODY, false );
		}
		spawnArgs.SetBool( "motorPlaying", moving );
	}
}

// AI_Droid.cpp: pain clears SCF_LOOK_FOR_ENEMIES and the next Droid_Run consumes BACKINGUP.
bool jkxMouseDroid::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	spawnArgs.SetBool( "look_for_enemies", false );
	spawnArgs.SetBool( "backingUp", true );
	const bool pain = jkxGroundDroid::Pain( inflictor, attacker, damage, dir, location );
	if ( !spawnArgs.GetBool( "ignore_pain" ) && gameLocal.time >= spawnArgs.GetInt( "painVoiceTime" ) ) {
		const int	percent = health * 100 / Max( 1, spawnArgs.GetInt( "health", "10" ) );
		const char *sound	= percent < 25	 ? "snd_pain100"
							  : percent < 50 ? "snd_pain75"
							  : percent < 75 ? "snd_pain50"
											 : "snd_pain25";
		StartSound( sound, SND_CHANNEL_VOICE, 0, false, NULL );
		spawnArgs.SetInt( "painVoiceTime", gameLocal.time + 500 );
	}
	return pain;
}

void jkxMouseDroid::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
							float damageScale, int location ) {
	const idDict *damage = gameLocal.FindEntityDefDict( damageDefName, false );
	const int	  before = health;
	jkxGroundDroid::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
	if ( health > 0 && health < before && damage && damage->GetBool( "demp" ) ) {
		spawnArgs.Delete( "backingUp" );
		spawnArgs.SetBool( "spinning", true );
		spawnArgs.SetInt( "shockedUntil", gameLocal.time + 3000 );
	}
}

void jkxMouseDroid::ThinkNPC( ) {
	if ( UsesDroidBehavior( ) && ( spawnArgs.GetBool( "backingUp" ) || spawnArgs.GetBool( "spinning" ) ) ) {
		const bool backing = spawnArgs.GetBool( "backingUp" );
		// Droid_Spin clears its state on the first tick unless a roam timer was set.
		// The mouse pain handler never starts that timer.
		if ( backing ) {
			TurnToward( move.current_yaw + 5.0f );
			Turn( );
		}
		const float speed = backing ? -GroundSpeed( true ) : 0.0f;
		physicsObj.SetDelta( viewAxis[ 0 ] * speed * MS2SEC( gameLocal.msec ) );
		idAnimatedEntity::Think( );
		TouchTriggers( );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "MOUSE_REACTION actor=%s state=%s speed=%.1f\n", GetName( ), backing ? "backing" : "spin",
							  speed );
		}
		spawnArgs.Delete( "backingUp" );
		spawnArgs.Delete( "spinning" );
		return;
	}
	jkxGroundDroid::ThinkNPC( );
}

void jkxMouseDroid::Event_Touch( idEntity *other, trace_t *trace ) {
	const float walkableNormal = 0.7f;
	if ( other->IsType( idPlayer::Type ) && other->health > 0 && health > 0 && physicsObj.HasGroundContacts( ) &&
		 trace->c.normal * -physicsObj.GetGravityNormal( ) >= walkableNormal ) {
		// JK2 sends a zero-damage pain event for standing on a droid.
		Pain( other, other, 0, vec3_origin, INVALID_JOINT );
	}
}

void jkxMouseDroid::OnDeath( ) {
	idAI::OnDeath( );
	ClearRemoteCommand( );
	GetPhysics( )->SetContents( 0 );
	GetPhysics( )->DisableClip( );
	StopSound( SND_CHANNEL_BODY, false );
	const idVec3 center = physicsObj.GetOrigin( ) + idVec3( 0, 0, 4 );
	gameLocal.PlayEffect( spawnArgs, "fx_death", center, viewAxis );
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
