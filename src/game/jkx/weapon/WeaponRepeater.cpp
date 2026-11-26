#include "../../Game_local.h"
#include "../../Weapon.h"
#include "../../Projectile.h"
#include "WeaponRepeater.h"
#include "WeaponE11.h"


CLASS_DECLARATION( jkxWeaponE11, jkxWeaponRepeater )
END_CLASS

jkxWeaponE11::fireProfile_t jkxWeaponRepeater::FireProfile( bool alternate ) const {
	return jkxWeaponFire::Profile( jk2::weapon_t::WP_REPEATER, alternate );
}

void jkxWeaponRepeater::OnLaunchProjectile( idProjectile *projectile ) {
	jkxWeaponE11::OnLaunchProjectile( projectile );
	if ( projectile == NULL ) {
		return;
	}
	const bool alternate = projectile->spawnArgs.GetBool( "repeater_alt" );
	idVec3	   velocity	 = projectile->GetPhysics( )->GetLinearVelocity( );
	jkxWeaponFire::FinishProjectile( *projectile );
	velocity = projectile->GetPhysics( )->GetLinearVelocity( );
	if ( cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_REPEATER_SHOT %d %d %d %.2f %.2f\n", gameLocal.time, int( alternate ), TotalAmmoCount( ),
						  velocity.Length( ), velocity.z );
	}
}
