#include "../../Game_local.h"
#include "../../Weapon.h"
#include "../../Projectile.h"
#include "WeaponTripMine.h"
#include "DeployedCharge.h"
#include "WeaponE11.h"
#include "WeaponDetPack.h"


CLASS_DECLARATION( jkxWeaponE11, jkxWeaponTripMine )
END_CLASS

jkxWeaponE11::fireProfile_t jkxWeaponTripMine::FireProfile( bool alternate ) const {
	return jkxWeaponFire::Profile( jk2::weapon_t::WP_TRIP_MINE, alternate );
}

void jkxWeaponTripMine::ProcessTrigger( bool alternate ) {
	if ( jkxDeployedCharge::CountOwned( owner ) < 16 ) {
		jkxWeaponE11::ProcessTrigger( alternate );
	}
}

void jkxWeaponTripMine::OnLaunchProjectile( idProjectile *projectile ) {
	jkxWeaponE11::OnLaunchProjectile( projectile );
	if ( projectile != NULL && cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_DEPLOY_SHOT name=%s role=%d proximity=%d ammo=%d\n", projectile->GetName( ),
						  projectile->spawnArgs.GetInt( "deploy" ), int( projectile->spawnArgs.GetBool( "proximity" ) ),
						  TotalAmmoCount( ) );
	}
}
