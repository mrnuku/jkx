#include "../../Game_local.h"
#include "../../Weapon.h"
#include "../../Projectile.h"
#include "WeaponFlechette.h"
#include "Weapon.h"


CLASS_DECLARATION( jkxWeapon, jkxWeaponFlechette )
END_CLASS

jkxWeapon::fireProfile_t jkxWeaponFlechette::FireProfile( bool alternate ) const {
	return jkxWeaponFire::Profile( jk2::weapon_t::WP_FLECHETTE, alternate );
}

void jkxWeaponFlechette::OnLaunchProjectile( idProjectile *projectile ) {
	jkxWeapon::OnLaunchProjectile( projectile );
	if ( projectile != NULL && cvarSystem->GetCVarBool( "developer" ) ) {
		const bool	 alternate = projectile->spawnArgs.GetBool( "flechette_grenade" );
		const idVec3 velocity  = projectile->GetPhysics( )->GetLinearVelocity( );
		gameLocal.Printf( "JKX_FLECHETTE_PROJECTILE %d %d %d %.2f %.2f\n", gameLocal.time, int( alternate ),
						  TotalAmmoCount( ), velocity.Length( ), velocity.z );
	}
}
