#include "../../Game_local.h"
#include "../../Weapon.h"
#include "Weapon.h"

CLASS_DECLARATION( rvWeapon, jkxWeapon )
END_CLASS

CLASS_STATES_DECLARATION( jkxWeapon )
STATE( "Raise", jkxWeapon::State_Raise )
STATE( "Lower", jkxWeapon::State_Lower )
STATE( "Idle", jkxWeapon::State_Idle )
END_CLASS_STATES

void jkxWeapon::Spawn( ) {
	SetState( "Raise", 0 );
}

void jkxWeapon::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( nextAttackTime );
	savefile->WriteBool( shotAnimating );
}

void jkxWeapon::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( nextAttackTime );
	savefile->ReadBool( shotAnimating );
}

void jkxWeapon::FireShot( bool altFire, const fireProfile_t &profile, float power ) {
	if ( !AttackWithAmmoCost( altFire, profile.numProjectiles, profile.spread, 0.0f, power, profile.energyPerShot,
							  true ) ) {
		return;
	}
	nextAttackTime = gameLocal.time + profile.fireTime;
	PlayAnim( ANIMCHANNEL_ALL, altFire ? "altfire" : "fire", 0 );
	shotAnimating = true;
	if ( AmmoAvailable( ) == 0 ) {
		const jk2::weapon_t fired = jkxWeaponFire::FromClass( GetClassname( ) );
		if ( fired == jk2::weapon_t::WP_THERMAL || fired == jk2::weapon_t::WP_TRIP_MINE ) {
			jkxWeaponFire::OutOfAmmoChange( *owner, fired );
			nextAttackTime = gameLocal.time + 50;
		}
	}
}

stateResult_t jkxWeapon::State_Raise( const stateParms_t &parms ) {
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

stateResult_t jkxWeapon::State_Lower( const stateParms_t &parms ) {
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

stateResult_t jkxWeapon::State_Idle( const stateParms_t &parms ) {
	if ( parms.stage == 0 ) {
		SetStatus( WP_READY );
		PlayCycle( ANIMCHANNEL_ALL, "idle", parms.blendFrames );
		return SRESULT_STAGE( 1 );
	}
	if ( wsfl.lowerWeapon ) {
		CancelTrigger( );
		SetState( "Lower", 0 );
		return SRESULT_DONE;
	}
	if ( shotAnimating && AnimDone( ANIMCHANNEL_ALL, 0 ) ) {
		PlayCycle( ANIMCHANNEL_ALL, "idle", 0 );
		shotAnimating = false;
	}
	bool altFire = false;
	if ( owner == NULL || wfl.disabled || IsHidden( ) || owner->health <= 0 || !owner->CanFire( ) ||
		 owner->GuiActive( ) ) {
		CancelTrigger( );
		return SRESULT_WAIT;
	}
	if ( !owner->GetHeldWeaponInput( altFire ) ) {
		CancelTrigger( );
		return SRESULT_WAIT;
	}
	ProcessTrigger( altFire );
	return SRESULT_WAIT;
}

void jkxWeapon::ProcessTrigger( bool altFire ) {
	if ( gameLocal.time < nextAttackTime || ( !altFire && !wsfl.attack ) ) {
		return;
	}
	// Alternate fire owns the frame even when it is unaffordable.
	const fireProfile_t profile = FireProfile( altFire );
	const int			ammo	= AmmoAvailable( );
	if ( ammo < 0 || ammo >= profile.energyPerShot ) {
		FireShot( altFire, profile );
	}
}

jkxWeapon::fireProfile_t jkxWeapon::FireProfile( bool altFire ) const {
	return jkxWeaponFire::Profile( jkxWeaponFire::FromClass( GetClassname( ) ), altFire );
}
