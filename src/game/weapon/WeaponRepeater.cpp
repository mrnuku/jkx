#include "../Game_local.h"
#include "../Weapon.h"
#include "../Projectile.h"
#include "WeaponRepeater.h"
#include "WeaponE11.h"


CLASS_DECLARATION( rvWeaponJKXE11, rvWeaponJKXRepeater )
END_CLASS

rvWeaponJKXE11::fireProfile_t rvWeaponJKXRepeater::FireProfile( bool alternate ) const {
	return alternate ? fireProfile_t{ 0.0f, 800, 8 } : fireProfile_t{ 1.4f, 50, 1 };
}

void rvWeaponJKXRepeater::OnLaunchProjectile( idProjectile *projectile ) {
	rvWeaponJKXE11::OnLaunchProjectile( projectile );
	if ( projectile == NULL ) {
		return;
	}
	const bool alternate = projectile->spawnArgs.GetBool( "jkx_repeater_alt" );
	idVec3	   velocity	 = projectile->GetPhysics( )->GetLinearVelocity( );
	if ( alternate ) {
		velocity.z += 40.0f;
		projectile->GetPhysics( )->SetLinearVelocity( velocity );
	}
	if ( cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_REPEATER_SHOT %d %d %d %.2f %.2f\n", gameLocal.time, int( alternate ), TotalAmmoCount( ),
						  velocity.Length( ), velocity.z );
	}
}
