#include "../../Game_local.h"
#include "../../Weapon.h"
#include "../../Projectile.h"
#include "WeaponFlechette.h"
#include "WeaponE11.h"


CLASS_DECLARATION( jkxWeaponE11, jkxWeaponFlechette )
END_CLASS

jkxWeaponE11::fireProfile_t jkxWeaponFlechette::FireProfile( bool alternate ) const {
	return jkxWeaponFire::Profile( jk2::weapon_t::WP_FLECHETTE, alternate );
}

void jkxWeaponFlechette::OnLaunchProjectile( idProjectile *projectile ) {
	jkxWeaponE11::OnLaunchProjectile( projectile );
	if ( projectile != NULL && cvarSystem->GetCVarBool( "developer" ) ) {
		const bool	 alternate = projectile->spawnArgs.GetBool( "flechette_grenade" );
		const idVec3 velocity  = projectile->GetPhysics( )->GetLinearVelocity( );
		gameLocal.Printf( "JKX_FLECHETTE_PROJECTILE %d %d %d %.2f %.2f\n", gameLocal.time, int( alternate ),
						  TotalAmmoCount( ), velocity.Length( ), velocity.z );
	}
}
