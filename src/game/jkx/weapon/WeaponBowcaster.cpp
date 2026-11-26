#include "../../Game_local.h"
#include "../../Weapon.h"
#include "../../Projectile.h"
#include "WeaponBowcaster.h"
#include "WeaponE11.h"


CLASS_DECLARATION( jkxWeaponE11, jkxWeaponBowcaster )
END_CLASS

void jkxWeaponBowcaster::CancelTrigger( ) {
	if ( chargeStart >= 0 ) {
		StopSound( SND_CHANNEL_ITEM, false );
		chargeStart = -1;
	}
}

void jkxWeaponBowcaster::CleanupWeapon( ) {
	CancelTrigger( );
}

void jkxWeaponBowcaster::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( chargeStart );
}

void jkxWeaponBowcaster::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( chargeStart );
	resumeCharge = chargeStart >= 0;
}

void jkxWeaponBowcaster::ProcessTrigger( bool alternate ) {
	if ( resumeCharge ) {
		resumeCharge = false;
		if ( !wsfl.attack || alternate ) {
			CancelTrigger( );
		}
	}
	if ( alternate ) {
		CancelTrigger( );
		if ( gameLocal.time >= nextAttackTime && AmmoAvailable( ) >= 5 ) {
			FireShot( true, jkxWeaponFire::Profile( jk2::weapon_t::WP_BOWCASTER, true ) );
		}
		return;
	}
	if ( chargeStart >= 0 ) {
		if ( wsfl.attack ) {
			return;
		}
		const int elapsed = Max( 0, gameLocal.time - chargeStart );
		const fireProfile_t profile = jkxWeaponFire::Profile( jk2::weapon_t::WP_BOWCASTER, false, elapsed );
		CancelTrigger( );
		// Preserve the historical all-or-nothing charged burst. Spending is
		// performed once by AttackWithAmmoCost, never once per projectile.
		const int cost = profile.cost;
		if ( AmmoAvailable( ) >= cost ) {
			FireShot( false, profile );
		}
		return;
	}
	if ( wsfl.attack && gameLocal.time >= nextAttackTime && AmmoAvailable( ) >= 5 ) {
		chargeStart = gameLocal.time;
		StartSound( "snd_charge", SND_CHANNEL_ITEM, 0, false, NULL );
	}
}

void jkxWeaponBowcaster::OnLaunchProjectile( idProjectile *projectile ) {
	jkxWeaponE11::OnLaunchProjectile( projectile );
	if ( projectile != NULL && cvarSystem->GetCVarBool( "developer" ) ) {
		const idVec3 velocity  = projectile->GetPhysics( )->GetLinearVelocity( );
		idVec3		 direction = velocity;
		direction.Normalize( );
		gameLocal.Printf( "JKX_BOWCASTER_PROJECTILE time=%d alt=%d ammo=%d speed=%.2f direction=%.6f %.6f %.6f\n",
						  gameLocal.time, int( projectile->spawnArgs.GetBool( "bowcaster_alt" ) ), TotalAmmoCount( ),
						  velocity.Length( ), double( direction.x ), double( direction.y ), double( direction.z ) );
	}
}
