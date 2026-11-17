#include "../Game_local.h"
#include "../Weapon.h"
#include "../Projectile.h"
#include "WeaponDisruptor.h"
#include "WeaponE11.h"


CLASS_DECLARATION( rvWeaponJKXE11, rvWeaponJKXDisruptor )
END_CLASS

void rvWeaponJKXDisruptor::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( chargeStart );
}

void rvWeaponJKXDisruptor::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( chargeStart );
	chargeStart = idMath::ClampInt( -1, gameLocal.time, chargeStart );
}

rvWeaponJKXE11::fireProfile_t rvWeaponJKXDisruptor::FireProfile( bool alternate ) const {
	return alternate ? fireProfile_t{ 0.0f, 1300, 3 } : fireProfile_t{ 0.0f, 600, 3 };
}

void rvWeaponJKXDisruptor::ProcessTrigger( bool alternate ) {
	if ( chargeStart >= 0 ) {
		if ( !wsfl.attack ) {
			ReleaseCharge( );
		}
		return;
	}
	if ( !wsfl.attack || alternate || gameLocal.time < nextAttackTime ) {
		return;
	}
	if ( owner->IsZoomed( ) ) {
		if ( AmmoAvailable( ) >= 3 ) {
			chargeStart = gameLocal.time;
			StartSound( "snd_charge", SND_CHANNEL_WEAPON, 0, false, NULL );
		}
		return;
	}
	const int before = AmmoAvailable( );
	FireShot( false, FireProfile( false ) );
	if ( AmmoAvailable( ) < before && cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_DISRUPTOR_SHOT %d 0 1 %d\n", gameLocal.time, TotalAmmoCount( ) );
	}
}

void rvWeaponJKXDisruptor::ReleaseCharge( ) {
	const int units = idMath::ClampInt( 1, 10, 1 + ( gameLocal.time - chargeStart ) / 150 );
	CancelTrigger( );
	fireProfile_t profile = FireProfile( true );
	profile.cost *= units;
	const bool full = units == 10;
	// The mutable attack dictionary is selected only for this synchronous shot.
	attackAltDict.SetFloat( "penetrate", full ? 1.0f : 0.0f );
	attackAltDict.SetBool( "penetrate_damageable", full );
	attackAltDict.SetInt( "penetrate_max_hits", full ? 3 : 0 );
	attackAltDict.SetBool( "hide_killed", full );
	const int before = AmmoAvailable( );
	FireShot( true, profile, float( units ) );
	if ( AmmoAvailable( ) < before && cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_DISRUPTOR_SHOT %d 1 %d %d\n", gameLocal.time, units, TotalAmmoCount( ) );
	}
}

void rvWeaponJKXDisruptor::CancelTrigger( ) {
	if ( chargeStart >= 0 ) {
		chargeStart = -1;
		StopSound( SND_CHANNEL_WEAPON, false );
	}
}
