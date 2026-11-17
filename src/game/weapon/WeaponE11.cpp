#include "../Game_local.h"
#include "../Weapon.h"
#include "../Projectile.h"
#include "WeaponE11.h"
#include "WeaponRepeater.h"
#include "WeaponFlechette.h"
#include "WeaponRocket.h"
#include "WeaponDEMP2.h"
#include "WeaponThermal.h"
#include "WeaponBowcaster.h"
#include "WeaponDisruptor.h"
#include "WeaponTripMine.h"


// JK2 retail ext_data/weapons.dat supplies cadence and ammo costs.
// Raven code/game/g_weapon.cpp supplies spread and the alternate upward kick.


// Historical Arsenal.h/Arsenal.cpp charge policy for both Thermal modes.


// Rebuilt from the historical JKX arsenal charge/spread policy (1b7f5a605).
// The shared native helper owns the existing 300-cell campaign reserve.


// Historical feature/jkx Arsenal.cpp uses zoomed primary hold/release;
// the zoom button itself only controls the SDK's normal zoom state.


CLASS_DECLARATION( rvWeapon, jkxWeaponE11 )
END_CLASS

CLASS_STATES_DECLARATION( jkxWeaponE11 )
STATE( "Raise", jkxWeaponE11::State_Raise )
STATE( "Lower", jkxWeaponE11::State_Lower )
STATE( "Idle", jkxWeaponE11::State_Idle )
END_CLASS_STATES

void jkxWeaponE11::Spawn( ) {
	SetState( "Raise", 0 );
}

void jkxWeaponE11::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( nextAttackTime );
	savefile->WriteBool( shotAnimating );
}

void jkxWeaponE11::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( nextAttackTime );
	savefile->ReadBool( shotAnimating );
}

jkxWeaponE11::fireProfile_t jkxWeaponE11::FireProfile( bool alternate ) const {
	return alternate ? fireProfile_t{ 1.5f, 150, 2 } : fireProfile_t{ 0.5f, 350, 1 };
}

void jkxWeaponE11::FireShot( bool alternate, const fireProfile_t &profile, float power ) {
	if ( !AttackWithAmmoCost( alternate, profile.projectiles, profile.spread, 0.0f, power, profile.cost, true ) ) {
		return;
	}
	nextAttackTime = gameLocal.time + profile.cadence;
	StartSound( alternate ? "snd_alt_fire" : "snd_fire", SND_CHANNEL_WEAPON, 0, false, NULL );
	PlayAnim( ANIMCHANNEL_ALL, alternate ? "altfire" : "fire", 0 );
	shotAnimating = true;
}

stateResult_t jkxWeaponE11::State_Raise( const stateParms_t &parms ) {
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

stateResult_t jkxWeaponE11::State_Lower( const stateParms_t &parms ) {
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

stateResult_t jkxWeaponE11::State_Idle( const stateParms_t &parms ) {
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
	bool alternate = false;
	if ( owner == NULL || wfl.disabled || IsHidden( ) || owner->health <= 0 || !owner->CanFire( ) ||
		 owner->GuiActive( ) ) {
		CancelTrigger( );
		return SRESULT_WAIT;
	}
	if ( !owner->GetHeldWeaponInput( alternate ) ) {
		CancelTrigger( );
		return SRESULT_WAIT;
	}
	ProcessTrigger( alternate );
	return SRESULT_WAIT;
}

void jkxWeaponE11::ProcessTrigger( bool alternate ) {
	if ( gameLocal.time < nextAttackTime || ( !alternate && !wsfl.attack ) ) {
		return;
	}
	// Alternate fire owns the frame even when it is unaffordable.
	const fireProfile_t profile = FireProfile( alternate );
	const int ammo = AmmoAvailable( );
	if ( ammo < 0 || ammo >= profile.cost ) {
		FireShot( alternate, profile );
	}
}
