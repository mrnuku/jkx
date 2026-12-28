// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../Weapon.h"
#include "../../Projectile.h"
#include "WeaponBowcaster.h"
#include "TriggerPolicy.h"
#include "../sp/weapon/LastCharge.h"
#include "Weapon.h"


CLASS_DECLARATION( jkxWeapon, jkxWeaponBowcaster )
END_CLASS

void jkxWeaponBowcaster::CancelTrigger( ) {
	if ( weaponChargeTime >= 0 ) {
		StopSound( SND_CHANNEL_ITEM, false );
		weaponChargeTime = -1;
	}
}

void jkxWeaponBowcaster::CleanupWeapon( ) {
	resumeCharge = false;
	jkxWeapon::CleanupWeapon( );
}

void jkxWeaponBowcaster::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( weaponChargeTime );
}

void jkxWeaponBowcaster::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( weaponChargeTime );
	resumeCharge = weaponChargeTime >= 0;
}

void jkxWeaponBowcaster::ProcessTrigger( bool altFire ) {
	const jkx::chargeButton_t button = jkx::BowcasterButton( wsfl.attack, altFire );
	if ( resumeCharge ) {
		resumeCharge = false;
		if ( button != jkx::chargeButton_t::PRIMARY ) {
			CancelTrigger( );
		}
	}
	if ( button == jkx::chargeButton_t::ALT_FIRE ) {
		CancelTrigger( );
		const fireProfile_t profile = jkxWeaponFire::Profile( *owner, jkx::weapon_t::WP_BOWCASTER, true );
		if ( gameLocal.time >= nextAttackTime &&
			 AmmoAvailable( ) >= ( gameLocal.isMultiplayer ? 5 : profile.energyPerShot ) ) {
			FireShot( true, profile, profile.power );
		}
		return;
	}
	if ( weaponChargeTime >= 0 ) {
		if ( wsfl.attack && jkxWeaponFire::HoldCharge( *owner, weaponChargeTime ) ) {
			return;
		}
		// On a forced MP release, PM_DoChargedWeapons restores ATTACK
		// without clearing ALT_ATTACK. PM_Weapon then prefers alternate.
		const bool			alternate = gameLocal.isMultiplayer && altFire;
		const int			elapsed = Max( 0, gameLocal.time - weaponChargeTime );
		const fireProfile_t profile	  = jkxWeaponFire::Profile( *owner, jkx::weapon_t::WP_BOWCASTER, alternate, elapsed,
																gameLocal.isMultiplayer ? -1 : AmmoAvailable( ) );
		CancelTrigger( );
		// Raven's PM_DoChargedWeapons reasserts attack on button-up. This
		// release path calls FireShot directly after the MP drain has run.
		if ( AmmoAvailable( ) >= profile.energyPerShot ) {
			FireShot( alternate, profile, profile.power );
		}
		return;
	}
	const int ammo = AmmoAvailable( );
	if ( wsfl.attack && gameLocal.time >= nextAttackTime &&
		 ( gameLocal.isMultiplayer ? ammo >= 5 : jkx::CanStartChargeSP( ammo ) ) ) {
		weaponChargeTime = gameLocal.time;
		StartSound( "snd_charge", SND_CHANNEL_ITEM, 0, false, NULL );
		if ( !jkxWeaponFire::HoldCharge( *owner, weaponChargeTime ) ) {
			CancelTrigger( );
			const fireProfile_t profile = FireProfile( altFire );
			FireShot( altFire, profile, profile.power );
		}
	}
}

void jkxWeaponBowcaster::OnLaunchProjectile( idProjectile *projectile ) {
	jkxWeapon::OnLaunchProjectile( projectile );
	if ( projectile != NULL && cvarSystem->GetCVarBool( "developer" ) ) {
		const idVec3 velocity  = projectile->GetPhysics( )->GetLinearVelocity( );
		idVec3		 direction = velocity;
		direction.Normalize( );
		gameLocal.Printf( "JKX_BOWCASTER_PROJECTILE time=%d alt=%d ammo=%d speed=%.2f direction=%.6f %.6f %.6f\n",
						  gameLocal.time, int( projectile->spawnArgs.GetBool( "bowcaster_alt" ) ), TotalAmmoCount( ),
						  velocity.Length( ), double( direction.x ), double( direction.y ), double( direction.z ) );
	}
}
