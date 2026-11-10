#include "../Game_local.h"
#include "../Weapon.h"

class rvWeaponJKXE11 : public rvWeapon {
public:
	CLASS_PROTOTYPE( rvWeaponJKXE11 );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	void FireShot( bool alternate, int cost );
	stateResult_t State_Raise( const stateParms_t &parms );
	stateResult_t State_Lower( const stateParms_t &parms );
	stateResult_t State_Idle( const stateParms_t &parms );
	CLASS_STATES_PROTOTYPE( rvWeaponJKXE11 );

	bool shotAnimating = false;
};

CLASS_DECLARATION( rvWeapon, rvWeaponJKXE11 )
END_CLASS

CLASS_STATES_DECLARATION( rvWeaponJKXE11 )
STATE( "Raise", rvWeaponJKXE11::State_Raise )
STATE( "Lower", rvWeaponJKXE11::State_Lower )
STATE( "Idle", rvWeaponJKXE11::State_Idle )
END_CLASS_STATES

void rvWeaponJKXE11::Spawn( ) {
	SetState( "Raise", 0 );
}

void rvWeaponJKXE11::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( nextAttackTime );
	savefile->WriteBool( shotAnimating );
}

void rvWeaponJKXE11::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( nextAttackTime );
	savefile->ReadBool( shotAnimating );
}

void rvWeaponJKXE11::FireShot( bool alternate, int cost ) {
	const float spread	= alternate ? 1.5f : 0.5f;
	const int	cadence = alternate ? 150 : 350;
	AttackWithAmmoCost( alternate, 1, spread, 0.0f, 1.0f, cost, true );
	nextAttackTime = gameLocal.time + cadence;
	StartSound( alternate ? "snd_alt_fire" : "snd_fire", SND_CHANNEL_WEAPON, 0, false, NULL );
	PlayAnim( ANIMCHANNEL_ALL, alternate ? "altfire" : "fire", 0 );
	shotAnimating = true;
}

stateResult_t rvWeaponJKXE11::State_Raise( const stateParms_t &parms ) {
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

stateResult_t rvWeaponJKXE11::State_Lower( const stateParms_t &parms ) {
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

stateResult_t rvWeaponJKXE11::State_Idle( const stateParms_t &parms ) {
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
	// Alternate fire owns the frame even when the two-unit shot is unaffordable.
	const int cost = alternate ? 2 : 1;
	const int ammo = AmmoAvailable( );
	if ( ammo < 0 || ammo >= cost ) {
		FireShot( alternate, cost );
	}
	return SRESULT_WAIT;
}
