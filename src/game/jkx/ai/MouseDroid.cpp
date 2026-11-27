#include "../../Game_local.h"
#include "MouseDroid.h"

CLASS_DECLARATION( jkxGroundDroid, jkxMouseDroid )
EVENT( EV_Touch, jkxMouseDroid::Event_Touch )
END_CLASS

void jkxMouseDroid::Spawn( ) {
	physicsObj.SetMaxStepHeight( 8.0f );
	combat.fl.ignoreEnemies = true;
	fl.notarget				= true;
	allowJointMod			= false;
	allowEyeFocus			= false;
}

void jkxMouseDroid::Think( ) {
	const idVec3 before = physicsObj.GetOrigin( );
	jkxGroundDroid::Think( );
	if ( health <= 0 ) {
		return;
	}
	const bool moving = before.Dist2XY( physicsObj.GetOrigin( ) ) > Square( 0.1f );
	if ( moving != spawnArgs.GetBool( "motorPlaying" ) ) {
		if ( moving ) {
			StartSound( "snd_motor", SND_CHANNEL_BODY, 0, false, NULL );
		} else {
			StopSound( SND_CHANNEL_BODY, false );
		}
		spawnArgs.SetBool( "motorPlaying", moving );
	}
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
	Hide( );
	spawnArgs.Delete( "source_script_targetname" );
	const char *target = spawnArgs.GetString( "mouse_respawn_target" );
	if ( target[ 0 ] != '\0' ) {
		ActivateNamedTargets( target, GetName( ), this );
	}
	PostEventMS( &EV_Remove, 0 );
}
