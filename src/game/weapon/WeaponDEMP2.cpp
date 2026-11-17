#include "../Game_local.h"
#include "../Weapon.h"
#include "../Projectile.h"
#include "WeaponDEMP2.h"
#include "WeaponE11.h"


CLASS_DECLARATION( rvWeaponJKXE11, rvWeaponJKXDEMP2 )
END_CLASS

void rvWeaponJKXDEMP2::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( chargeStart );
}

void rvWeaponJKXDEMP2::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( chargeStart );
	chargeStart = idMath::ClampInt( -1, gameLocal.time, chargeStart );
}

rvWeaponJKXE11::fireProfile_t rvWeaponJKXDEMP2::FireProfile( bool alternate ) const {
	// Retail ext_data/weapons.dat; the historical alternate spent one
	// ten-cell packet per admitted charge stage.
	return alternate ? fireProfile_t{ 0.0f, 1200, 10 } : fireProfile_t{ 0.0f, 450, 8 };
}

void rvWeaponJKXDEMP2::ProcessTrigger( bool alternate ) {
	if ( chargeStart >= 0 ) {
		if ( alternate ) {
			return;
		}
		const int charge = idMath::ClampInt( 1, 3, 1 + ( gameLocal.time - chargeStart ) / 500 );
		CancelTrigger( );
		fireProfile_t profile = FireProfile( true );
		profile.cost *= charge;
		firingCharge = charge;
		FireShot( true, profile, float( charge ) );
		firingCharge = 0;
		return;
	}
	if ( alternate ) {
		if ( gameLocal.time >= nextAttackTime && AmmoAvailable( ) >= FireProfile( true ).cost ) {
			chargeStart = gameLocal.time;
			StartSound( "snd_charge", SND_CHANNEL_WEAPON, 0, false, NULL );
		}
		return;
	}
	rvWeaponJKXE11::ProcessTrigger( false );
}

void rvWeaponJKXDEMP2::CancelTrigger( ) {
	if ( chargeStart >= 0 ) {
		chargeStart = -1;
		StopSound( SND_CHANNEL_WEAPON, false );
	}
}

void rvWeaponJKXDEMP2::OnLaunchProjectile( idProjectile *projectile ) {
	rvWeaponJKXE11::OnLaunchProjectile( projectile );
	if ( projectile != NULL && cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_DEMP2_SHOT %d %d %d %.2f\n", gameLocal.time, firingCharge, TotalAmmoCount( ),
						  projectile->GetPhysics( )->GetLinearVelocity( ).Length( ) );
	}
}
