#include "../Game_local.h"
#include "../Weapon.h"
#include "../Projectile.h"
#include "WeaponBowcaster.h"
#include "WeaponE11.h"


CLASS_DECLARATION( rvWeaponJKXE11, rvWeaponJKXBowcaster )
END_CLASS

void rvWeaponJKXBowcaster::CancelTrigger( ) {
	if ( chargeStart >= 0 ) {
		StopSound( SND_CHANNEL_ITEM, false );
		chargeStart = -1;
	}
}

void rvWeaponJKXBowcaster::CleanupWeapon( ) {
	CancelTrigger( );
}

void rvWeaponJKXBowcaster::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( chargeStart );
}

void rvWeaponJKXBowcaster::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( chargeStart );
	resumeCharge = chargeStart >= 0;
}

void rvWeaponJKXBowcaster::ProcessTrigger( bool alternate ) {
	if ( resumeCharge ) {
		resumeCharge = false;
		if ( !wsfl.attack || alternate ) {
			CancelTrigger( );
		}
	}
	if ( alternate ) {
		CancelTrigger( );
		if ( gameLocal.time >= nextAttackTime && AmmoAvailable( ) >= 5 ) {
			FireShot( true, fireProfile_t{ 5.0f, 400, 5 } );
		}
		return;
	}
	if ( chargeStart >= 0 ) {
		if ( wsfl.attack ) {
			return;
		}
		const int elapsed = Max( 0, gameLocal.time - chargeStart );
		const int count	  = 1 + Min( 4, elapsed / 200 );
		CancelTrigger( );
		// Preserve the historical all-or-nothing charged burst. Spending is
		// performed once by AttackWithAmmoCost, never once per projectile.
		const int cost = 5 * count;
		if ( AmmoAvailable( ) >= cost ) {
			FireShot( false, fireProfile_t{ 5.0f, 750, cost, count } );
		}
		return;
	}
	if ( wsfl.attack && gameLocal.time >= nextAttackTime && AmmoAvailable( ) >= 5 ) {
		chargeStart = gameLocal.time;
		StartSound( "snd_charge", SND_CHANNEL_ITEM, 0, false, NULL );
	}
}

void rvWeaponJKXBowcaster::OnLaunchProjectile( idProjectile *projectile ) {
	rvWeaponJKXE11::OnLaunchProjectile( projectile );
	if ( projectile != NULL && cvarSystem->GetCVarBool( "developer" ) ) {
		const idVec3 velocity  = projectile->GetPhysics( )->GetLinearVelocity( );
		idVec3		 direction = velocity;
		direction.Normalize( );
		gameLocal.Printf( "JKX_BOWCASTER_PROJECTILE time=%d alt=%d ammo=%d speed=%.2f direction=%.6f %.6f %.6f\n",
						  gameLocal.time, int( projectile->spawnArgs.GetBool( "jkx_bowcaster_alt" ) ),
						  TotalAmmoCount( ), velocity.Length( ), double( direction.x ), double( direction.y ),
						  double( direction.z ) );
	}
}
