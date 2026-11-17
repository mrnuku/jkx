#include "../Game_local.h"
#include "../Weapon.h"

class rvWeaponJKXBryar : public rvWeapon {
public:
	CLASS_PROTOTYPE( rvWeaponJKXBryar );

	int JKXChargeStart( ) const override {
		return chargeStart;
	}

	void Spawn( );
	void CleanupWeapon( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	void CancelCharge( );
	void FireShot( bool alternate, int charge, float impactCharge = 0.0f );
	stateResult_t State_Raise( const stateParms_t &parms );
	stateResult_t State_Lower( const stateParms_t &parms );
	stateResult_t State_Idle( const stateParms_t &parms );
	CLASS_STATES_PROTOTYPE( rvWeaponJKXBryar );

	int	 chargeStart	   = -1;
	bool requireAltRelease = false;
	bool shotAnimating	   = false;
	bool resumeCharge	   = false;
};

CLASS_DECLARATION( rvWeapon, rvWeaponJKXBryar )
END_CLASS

CLASS_STATES_DECLARATION( rvWeaponJKXBryar )
STATE( "Raise", rvWeaponJKXBryar::State_Raise )
STATE( "Lower", rvWeaponJKXBryar::State_Lower )
STATE( "Idle", rvWeaponJKXBryar::State_Idle )
END_CLASS_STATES

void rvWeaponJKXBryar::Spawn( ) {
	SetState( "Raise", 0 );
}

void rvWeaponJKXBryar::CancelCharge( ) {
	if ( chargeStart >= 0 ) {
		StopSound( SND_CHANNEL_ITEM, false );
		chargeStart = -1;
	}
}

void rvWeaponJKXBryar::CleanupWeapon( ) {
	CancelCharge( );
}

void rvWeaponJKXBryar::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( nextAttackTime );
	savefile->WriteInt( chargeStart );
	savefile->WriteBool( requireAltRelease );
	savefile->WriteBool( shotAnimating );
}

void rvWeaponJKXBryar::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( nextAttackTime );
	savefile->ReadInt( chargeStart );
	savefile->ReadBool( requireAltRelease );
	savefile->ReadBool( shotAnimating );
	resumeCharge = chargeStart >= 0;
}

void rvWeaponJKXBryar::FireShot( bool alternate, int charge, float impactCharge ) {
	// The projectile carries visual charge separately from its stepped damage.
	AttackWithAmmoCost( alternate, 1, 0.0f, 0.0f, float( charge ), charge, true, impactCharge );
	nextAttackTime = gameLocal.time + 400;
	StartSound( alternate ? "snd_alt_fire" : "snd_fire", SND_CHANNEL_WEAPON, 0, false, NULL );
	PlayAnim( ANIMCHANNEL_ALL, alternate ? "altfire" : "fire", 0 );
	shotAnimating = true;
}

stateResult_t rvWeaponJKXBryar::State_Raise( const stateParms_t &parms ) {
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

stateResult_t rvWeaponJKXBryar::State_Lower( const stateParms_t &parms ) {
	if ( parms.stage == 0 ) {
		CancelCharge( );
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

stateResult_t rvWeaponJKXBryar::State_Idle( const stateParms_t &parms ) {
	if ( parms.stage == 0 ) {
		SetStatus( WP_READY );
		PlayCycle( ANIMCHANNEL_ALL, "idle", parms.blendFrames );
		return SRESULT_STAGE( 1 );
	}
	if ( wsfl.lowerWeapon ) {
		SetState( "Lower", 0 );
		return SRESULT_DONE;
	}
	bool alternate = false;
	if ( owner == NULL || !owner->GetJKXHeldWeaponInput( alternate ) ) {
		CancelCharge( );
		resumeCharge	  = false;
		requireAltRelease = alternate;
		return SRESULT_WAIT;
	}
	if ( resumeCharge ) {
		// Loading while the button is up must not fire a charged shot by itself.
		resumeCharge = false;
		if ( !alternate ) {
			CancelCharge( );
		}
	}
	if ( requireAltRelease ) {
		requireAltRelease = alternate;
		return SRESULT_WAIT;
	}
	if ( shotAnimating && AnimDone( ANIMCHANNEL_ALL, 0 ) ) {
		PlayCycle( ANIMCHANNEL_ALL, "idle", 0 );
		shotAnimating = false;
	}
	const int ammo = AmmoAvailable( );
	if ( alternate ) {
		if ( chargeStart < 0 && ammo != 0 && gameLocal.time >= nextAttackTime ) {
			chargeStart = gameLocal.time;
			StartSound( "snd_charge", SND_CHANNEL_ITEM, 0, false, NULL );
		}
		return SRESULT_WAIT;
	}
	if ( chargeStart >= 0 ) {
		constexpr int chargeStep = 200;
		constexpr int maxCharge	 = 5;
		const int	  held		 = gameLocal.time - chargeStart;
		const int	  level		 = idMath::ClampInt( 1, maxCharge, held / chargeStep );
		CancelCharge( );
		if ( ammo != 0 ) {
			const int	availableCharge = ammo < 0 ? maxCharge : Min( ammo, maxCharge );
			const float visualCharge	= idMath::ClampFloat( 0.0f, float( availableCharge ) / maxCharge,
															  float( held ) / ( chargeStep * maxCharge ) );
			FireShot( true, Min( level, availableCharge ), visualCharge );
		}
		return SRESULT_WAIT;
	}
	if ( wsfl.attack && ammo != 0 && gameLocal.time >= nextAttackTime ) {
		FireShot( false, 1 );
		return SRESULT_WAIT;
	}
	return SRESULT_WAIT;
}
