#include "../Game_local.h"
#include "../Weapon.h"
#include "../Projectile.h"
#include "WeaponTripMine.h"
#include "../DeployedCharge.h"
#include "WeaponE11.h"
#include "WeaponDetPack.h"


CLASS_DECLARATION( jkxWeaponE11, jkxWeaponTripMine )
END_CLASS

jkxWeaponE11::fireProfile_t jkxWeaponTripMine::FireProfile( bool alternate ) const {
	return alternate ? fireProfile_t{ 0.0f, 400, 1 } : fireProfile_t{ 0.0f, 800, 1 };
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
