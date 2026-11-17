#include "../Game_local.h"
#include "../Weapon.h"
#include "../Projectile.h"
#include "WeaponTripMine.h"
#include "../DeployedCharge.h"
#include "WeaponE11.h"
#include "WeaponDetPack.h"


CLASS_DECLARATION( rvWeaponJKXE11, rvWeaponJKXTripMine )
END_CLASS

rvWeaponJKXE11::fireProfile_t rvWeaponJKXTripMine::FireProfile( bool alternate ) const {
	return alternate ? fireProfile_t{ 0.0f, 400, 1 } : fireProfile_t{ 0.0f, 800, 1 };
}

void rvWeaponJKXTripMine::ProcessTrigger( bool alternate ) {
	if ( idJKXDeployedCharge::CountOwned( owner ) < 16 ) {
		rvWeaponJKXE11::ProcessTrigger( alternate );
	}
}

void rvWeaponJKXTripMine::OnLaunchProjectile( idProjectile *projectile ) {
	rvWeaponJKXE11::OnLaunchProjectile( projectile );
	if ( projectile != NULL && cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_DEPLOY_SHOT name=%s role=%d proximity=%d ammo=%d\n", projectile->GetName( ),
						  projectile->spawnArgs.GetInt( "jkx_deploy" ),
						  int( projectile->spawnArgs.GetBool( "jkx_proximity" ) ), TotalAmmoCount( ) );
	}
}
