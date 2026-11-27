#include "../../Game_local.h"
#include "../../Weapon.h"
#include "WeaponBryar.h"
#include "WeaponFire.h"


CLASS_DECLARATION( rvWeapon, jkxWeaponBryar )
END_CLASS

CLASS_STATES_DECLARATION( jkxWeaponBryar )
STATE( "Raise", jkxWeaponBryar::State_Raise )
STATE( "Lower", jkxWeaponBryar::State_Lower )
STATE( "Idle", jkxWeaponBryar::State_Idle )
END_CLASS_STATES

void jkxWeaponBryar::Spawn( ) {
	lowAmmo = 15;
	SetState( "Raise", 0 );
}

void jkxWeaponBryar::CancelCharge( ) {
	if ( chargeStart >= 0 ) {
		StopSound( SND_CHANNEL_ITEM, false );
		chargeStart = -1;
	}
}

void jkxWeaponBryar::CleanupWeapon( ) {
	CancelCharge( );
}

void jkxWeaponBryar::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( nextAttackTime );
	savefile->WriteInt( chargeStart );
	savefile->WriteBool( requireAltRelease );
	savefile->WriteBool( shotAnimating );
}

void jkxWeaponBryar::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( nextAttackTime );
	savefile->ReadInt( chargeStart );
	savefile->ReadBool( requireAltRelease );
	savefile->ReadBool( shotAnimating );
	resumeCharge = chargeStart >= 0;
}

void jkxWeaponBryar::FireShot( bool alternate, int charge, float impactCharge ) {
	// The projectile carries visual charge separately from its stepped damage.
	if ( !AttackWithAmmoCost( alternate, 1, 0.0f, 0.0f, float( charge ), charge, true, impactCharge ) ) {
		return;
	}
	const int previousDeadline = nextAttackTime;
	nextAttackTime = gameLocal.time + jkxWeaponFire::Profile( jk2::weapon_t::WP_BRYAR_PISTOL, alternate ).cadence;
	if ( !alternate && previousDeadline > gameLocal.previousTime ) {
		nextAttackTime -= gameLocal.time - previousDeadline;
	}
	PlayAnim( ANIMCHANNEL_ALL, alternate ? "altfire" : "fire", 0 );
	shotAnimating = true;
}

stateResult_t jkxWeaponBryar::State_Raise( const stateParms_t &parms ) {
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

stateResult_t jkxWeaponBryar::State_Lower( const stateParms_t &parms ) {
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

stateResult_t jkxWeaponBryar::State_Idle( const stateParms_t &parms ) {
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
	if ( owner == NULL || !owner->GetHeldWeaponInput( alternate ) ) {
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
	if ( ammo == 0 && ( alternate || wsfl.attack || chargeStart >= 0 ) && gameLocal.time >= nextAttackTime ) {
		CancelCharge( );
		nextAttackTime = gameLocal.time + 500;
		jkxWeaponFire::SelectAfterEmpty( *owner, jk2::weapon_t::WP_BRYAR_PISTOL );
		return SRESULT_WAIT;
	}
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
		const int	  level		 = jkxWeaponFire::Profile( jk2::weapon_t::WP_BRYAR_PISTOL, true, held ).charge;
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
