#include "../Game_local.h"
#include "../Weapon.h"
#include "WeaponBaton.h"


CLASS_DECLARATION( rvWeapon, jkxWeaponBaton )
END_CLASS

CLASS_STATES_DECLARATION( jkxWeaponBaton )
STATE( "Raise", jkxWeaponBaton::State_Raise )
STATE( "Lower", jkxWeaponBaton::State_Lower )
STATE( "Idle", jkxWeaponBaton::State_Idle )
END_CLASS_STATES

void jkxWeaponBaton::Spawn( ) {
	SetState( "Raise", 0 );
}

void jkxWeaponBaton::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( nextAttackTime );
	savefile->WriteBool( shotAnimating );
}

void jkxWeaponBaton::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( nextAttackTime );
	savefile->ReadBool( shotAnimating );
}

void jkxWeaponBaton::Strike( ) {
	// Both historical JK2 fire modes use the same short, ammo-free strike.
	const idVec3 start	   = owner->GetEyePosition( );
	const idVec3 direction = owner->viewAngles.ToForward( );
	trace_t		 trace;
	gameLocal.TracePoint( owner, trace, start, start + 64.0f * direction, MASK_SHOT_BOUNDINGBOX, owner );
	if ( trace.fraction < 1.0f && trace.c.entityNum >= 0 && trace.c.entityNum < ENTITYNUM_MAX_NORMAL ) {
		idEntity *victim = gameLocal.entities[ trace.c.entityNum ];
		if ( victim != NULL && victim->fl.takedamage ) {
			victim->Damage( owner, owner, direction, "damage_baton", 1.0f, INVALID_JOINT );
			StartSound( "snd_hit", SND_CHANNEL_ITEM, 0, false, NULL );
		}
	}
	gameLocal.AlertAI( owner );
	nextAttackTime = gameLocal.time + 400;
	StartSound( "snd_fire", SND_CHANNEL_WEAPON, 0, false, NULL );
	PlayAnim( ANIMCHANNEL_ALL, "fire", 0 );
	shotAnimating = true;
}

stateResult_t jkxWeaponBaton::State_Raise( const stateParms_t &parms ) {
	if ( parms.stage == 0 ) {
		SetStatus( WP_RISING );
		PlayAnim( ANIMCHANNEL_ALL, "raise", parms.blendFrames );
		return SRESULT_STAGE( 1 );
	}
	if ( wsfl.lowerWeapon ) {
		SetState( "Lower", 0 );
		return SRESULT_DONE;
	}
	if ( AnimDone( ANIMCHANNEL_ALL, 0 ) ) {
		SetState( "Idle", 0 );
		return SRESULT_DONE;
	}
	return SRESULT_WAIT;
}

stateResult_t jkxWeaponBaton::State_Lower( const stateParms_t &parms ) {
	if ( parms.stage == 0 ) {
		shotAnimating = false;
		SetStatus( WP_LOWERING );
		PlayAnim( ANIMCHANNEL_ALL, "putaway", parms.blendFrames );
		return SRESULT_STAGE( 1 );
	}
	if ( parms.stage == 1 ) {
		if ( AnimDone( ANIMCHANNEL_ALL, 0 ) ) {
			SetStatus( WP_HOLSTERED );
			return SRESULT_STAGE( 2 );
		}
		return SRESULT_WAIT;
	}
	if ( wsfl.raiseWeapon ) {
		SetState( "Raise", parms.blendFrames );
		return SRESULT_DONE;
	}
	return SRESULT_WAIT;
}

stateResult_t jkxWeaponBaton::State_Idle( const stateParms_t &parms ) {
	if ( parms.stage == 0 ) {
		SetStatus( WP_READY );
		PlayCycle( ANIMCHANNEL_ALL, "idle", parms.blendFrames );
		return SRESULT_STAGE( 1 );
	}
	if ( wsfl.lowerWeapon ) {
		SetState( "Lower", 0 );
		return SRESULT_DONE;
	}
	if ( shotAnimating && AnimDone( ANIMCHANNEL_ALL, 0 ) ) {
		PlayCycle( ANIMCHANNEL_ALL, "idle", 0 );
		shotAnimating = false;
	}
	bool alternate = false;
	if ( owner == NULL || wfl.disabled || IsHidden( ) || !owner->GetHeldWeaponInput( alternate ) ||
		 gameLocal.time < nextAttackTime || ( !alternate && !wsfl.attack ) ) {
		return SRESULT_WAIT;
	}
	Strike( );
	return SRESULT_WAIT;
}
