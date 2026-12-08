#include "../../Game_local.h"
#include "../../Weapon.h"
#include "../../Projectile.h"
#include "WeaponDisruptor.h"
#include "Weapon.h"


CLASS_DECLARATION( jkxWeapon, jkxWeaponDisruptor )
END_CLASS

void jkxWeaponDisruptor::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( weaponChargeTime );
}

void jkxWeaponDisruptor::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( weaponChargeTime );
	weaponChargeTime = idMath::ClampInt( -1, gameLocal.time, weaponChargeTime );
}

jkxWeapon::fireProfile_t jkxWeaponDisruptor::FireProfile( bool altFire ) const {
	return jkxWeaponFire::Profile( jk2::weapon_t::WP_DISRUPTOR, altFire );
}

void jkxWeaponDisruptor::ProcessTrigger( bool altFire ) {
	if ( weaponChargeTime >= 0 ) {
		if ( !wsfl.attack ) {
			DisruptorAltFire( );
		}
		return;
	}
	if ( !wsfl.attack || altFire || gameLocal.time < nextAttackTime ) {
		return;
	}
	if ( owner->IsZoomed( ) ) {
		if ( AmmoAvailable( ) >= 3 ) {
			weaponChargeTime = gameLocal.time;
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

void jkxWeaponDisruptor::DisruptorAltFire( ) {
	const int units =
		jkxWeaponFire::Profile( jk2::weapon_t::WP_DISRUPTOR, true, gameLocal.time - weaponChargeTime ).charge;
	CancelTrigger( );
	fireProfile_t profile = FireProfile( true );
	profile.energyPerShot *= units;
	jkxWeaponFire::PrepareHitscan( attackAltDict, jk2::weapon_t::WP_DISRUPTOR, true, units );
	const int before = AmmoAvailable( );
	FireShot( true, profile, float( units ) );
	if ( AmmoAvailable( ) < before && cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_DISRUPTOR_SHOT %d 1 %d %d\n", gameLocal.time, units, TotalAmmoCount( ) );
	}
}

void jkxWeaponDisruptor::CancelTrigger( ) {
	if ( weaponChargeTime >= 0 ) {
		weaponChargeTime = -1;
		StopSound( SND_CHANNEL_WEAPON, false );
	}
}
