#include "../../Game_local.h"
#include "../../Weapon.h"
#include "../../Projectile.h"
#include "WeaponRepeater.h"
#include "Weapon.h"


CLASS_DECLARATION( jkxWeapon, jkxWeaponRepeater )
END_CLASS

jkxWeapon::fireProfile_t jkxWeaponRepeater::FireProfile( bool alternate ) const {
	return jkxWeaponFire::Profile( jk2::weapon_t::WP_REPEATER, alternate );
}

void jkxWeaponRepeater::OnLaunchProjectile( idProjectile *projectile ) {
	jkxWeapon::OnLaunchProjectile( projectile );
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
