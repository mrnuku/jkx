#include "../Game_local.h"
#include "../Weapon.h"
#include "../Projectile.h"
#include "WeaponFlechette.h"
#include "WeaponE11.h"


CLASS_DECLARATION( rvWeaponJKXE11, rvWeaponJKXFlechette )
END_CLASS

rvWeaponJKXE11::fireProfile_t rvWeaponJKXFlechette::FireProfile( bool alternate ) const {
	return alternate ? fireProfile_t{ 0.0f, 400, 8, 2 } : fireProfile_t{ 0.0f, 550, 8, 6 };
}

void rvWeaponJKXFlechette::OnLaunchProjectile( idProjectile *projectile ) {
	rvWeaponJKXE11::OnLaunchProjectile( projectile );
	if ( projectile != NULL && cvarSystem->GetCVarBool( "developer" ) ) {
		const bool	 alternate = projectile->spawnArgs.GetBool( "jkx_flechette_grenade" );
		const idVec3 velocity  = projectile->GetPhysics( )->GetLinearVelocity( );
		gameLocal.Printf( "JKX_FLECHETTE_PROJECTILE %d %d %d %.2f %.2f\n", gameLocal.time, int( alternate ),
						  TotalAmmoCount( ), velocity.Length( ), velocity.z );
	}
}
