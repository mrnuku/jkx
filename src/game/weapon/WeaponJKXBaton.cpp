#include "../Game_local.h"
#include "../Weapon.h"

class rvWeaponJKXBaton : public rvWeapon {
public:
	CLASS_PROTOTYPE( rvWeaponJKXBaton );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	void Strike( );
	stateResult_t State_Raise( const stateParms_t &parms );
	stateResult_t State_Lower( const stateParms_t &parms );
	stateResult_t State_Idle( const stateParms_t &parms );
	CLASS_STATES_PROTOTYPE( rvWeaponJKXBaton );

	bool shotAnimating = false;
};

CLASS_DECLARATION( rvWeapon, rvWeaponJKXBaton )
END_CLASS

CLASS_STATES_DECLARATION( rvWeaponJKXBaton )
STATE( "Raise", rvWeaponJKXBaton::State_Raise )
STATE( "Lower", rvWeaponJKXBaton::State_Lower )
STATE( "Idle", rvWeaponJKXBaton::State_Idle )
END_CLASS_STATES

void rvWeaponJKXBaton::Spawn( ) {
	SetState( "Raise", 0 );
}

void rvWeaponJKXBaton::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( nextAttackTime );
	savefile->WriteBool( shotAnimating );
}

void rvWeaponJKXBaton::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( nextAttackTime );
	savefile->ReadBool( shotAnimating );
}

void rvWeaponJKXBaton::Strike( ) {
	// Both historical JK2 fire modes use the same short, ammo-free strike.
	const idVec3 start	   = owner->GetEyePosition( );
	const idVec3 direction = owner->viewAngles.ToForward( );
	trace_t		 trace;
	gameLocal.TracePoint( owner, trace, start, start + 64.0f * direction, MASK_SHOT_BOUNDINGBOX, owner );
	if ( trace.fraction < 1.0f && trace.c.entityNum >= 0 && trace.c.entityNum < gameLocal.num_entities ) {
		idEntity *victim = gameLocal.entities[ trace.c.entityNum ];
		if ( victim != NULL && victim->fl.takedamage ) {
			victim->Damage( owner, owner, direction, "jkx_damage_baton", 1.0f, INVALID_JOINT );
			StartSound( "snd_hit", SND_CHANNEL_ITEM, 0, false, NULL );
		}
	}
	gameLocal.AlertAI( owner );
	nextAttackTime = gameLocal.time + 400;
	StartSound( "snd_fire", SND_CHANNEL_WEAPON, 0, false, NULL );
	PlayAnim( ANIMCHANNEL_ALL, "fire", 0 );
	shotAnimating = true;
}

stateResult_t rvWeaponJKXBaton::State_Raise( const stateParms_t &parms ) {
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

stateResult_t rvWeaponJKXBaton::State_Lower( const stateParms_t &parms ) {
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

stateResult_t rvWeaponJKXBaton::State_Idle( const stateParms_t &parms ) {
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
	if ( owner == NULL || wfl.disabled || IsHidden( ) || !owner->GetJKXHeldWeaponInput( alternate ) ||
		 gameLocal.time < nextAttackTime || ( !alternate && !wsfl.attack ) ) {
		return SRESULT_WAIT;
	}
	Strike( );
	return SRESULT_WAIT;
}
