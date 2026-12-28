// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../Weapon.h"
#include "../../Projectile.h"
#include "WeaponDEMP2.h"
#include "Demp.h"
#include "Weapon.h"
#include "../sp/weapon/LastCharge.h"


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
	return jkxWeaponFire::Profile( *owner, jkx::weapon_t::WP_DEMP2, altFire );
}

void jkxWeaponDEMP2::ProcessTrigger( bool altFire ) {
	if ( weaponChargeTime >= 0 ) {
		if ( altFire && jkxWeaponFire::HoldCharge( *owner, weaponChargeTime ) ) {
			return;
		}
		const int	  held	  = gameLocal.time - weaponChargeTime;
		fireProfile_t profile = jkxWeaponFire::Profile( *owner, jkx::weapon_t::WP_DEMP2, true, held, AmmoAvailable( ) );
		CancelTrigger( );
		firingCharge = profile.charge;
		tapFire		 = jkx::DempTapMP( held );
		FireShot( true, profile, profile.power );
		firingCharge = 0;
		return;
	}
	if ( altFire ) {
		const int ammo = AmmoAvailable( );
		if ( gameLocal.time >= nextAttackTime &&
			 ( gameLocal.isMultiplayer ? ammo >= 6 : jkx::CanStartChargeSP( ammo ) ) ) {
			weaponChargeTime = gameLocal.time;
			StartSound( "snd_charge", SND_CHANNEL_WEAPON, 0, false, NULL );
			if ( !jkxWeaponFire::HoldCharge( *owner, weaponChargeTime ) ) {
				CancelTrigger( );
				firingCharge = 1;
				tapFire		 = true;
				FireShot( true, FireProfile( true ) );
				firingCharge = 0;
			}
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
	if ( projectile && projectile->spawnArgs.GetBool( "demp2_alt" ) ) {
		// Quad damage changes power, never the number of charge steps.
		if ( jkx::DempArena( gameLocal.GameVariant( ) ) && !gameLocal.isClient ) {
			jkx::DempDetonateMP( *projectile, firingCharge, tapFire );
		} else {
			projectile->spawnArgs.SetInt( "demp2_charge", idMath::ClampInt( 1, 3, firingCharge ) );
		}
	}
	if ( projectile != NULL && cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_DEMP2_SHOT %d %d %d %.2f\n", gameLocal.time, firingCharge, TotalAmmoCount( ),
						  projectile->GetPhysics( )->GetLinearVelocity( ).Length( ) );
	}
}
