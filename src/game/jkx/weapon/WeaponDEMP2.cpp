#include "../../Game_local.h"
#include "../../Weapon.h"
#include "../../Projectile.h"
#include "WeaponDEMP2.h"
#include "Weapon.h"


CLASS_DECLARATION( jkxWeapon, jkxWeaponDEMP2 )
END_CLASS

void jkxWeaponDEMP2::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( weaponChargeTime );
}

void jkxWeaponDEMP2::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( weaponChargeTime );
	weaponChargeTime = idMath::ClampInt( -1, gameLocal.time, weaponChargeTime );
}

jkxWeapon::fireProfile_t jkxWeaponDEMP2::FireProfile( bool altFire ) const {
	return jkxWeaponFire::Profile( jk2::weapon_t::WP_DEMP2, altFire );
}

void jkxWeaponDEMP2::ProcessTrigger( bool altFire ) {
	if ( weaponChargeTime >= 0 ) {
		if ( altFire ) {
			return;
		}
		const int charge =
			jkxWeaponFire::Profile( jk2::weapon_t::WP_DEMP2, true, gameLocal.time - weaponChargeTime ).charge;
		CancelTrigger( );
		fireProfile_t profile = FireProfile( true );
		profile.energyPerShot *= charge;
		firingCharge = charge;
		FireShot( true, profile, float( charge ) );
		firingCharge = 0;
		return;
	}
	if ( altFire ) {
		if ( gameLocal.time >= nextAttackTime && AmmoAvailable( ) >= FireProfile( true ).energyPerShot ) {
			weaponChargeTime = gameLocal.time;
			StartSound( "snd_charge", SND_CHANNEL_WEAPON, 0, false, NULL );
		}
		return;
	}
	jkxWeapon::ProcessTrigger( false );
}

void jkxWeaponDEMP2::CancelTrigger( ) {
	if ( weaponChargeTime >= 0 ) {
		weaponChargeTime = -1;
		StopSound( SND_CHANNEL_WEAPON, false );
	}
}

void jkxWeaponDEMP2::OnLaunchProjectile( idProjectile *projectile ) {
	jkxWeapon::OnLaunchProjectile( projectile );
	if ( projectile != NULL && cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_DEMP2_SHOT %d %d %d %.2f\n", gameLocal.time, firingCharge, TotalAmmoCount( ),
						  projectile->GetPhysics( )->GetLinearVelocity( ).Length( ) );
	}
}
