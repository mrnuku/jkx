#include "../../Game_local.h"
#include "../../Weapon.h"
#include "../../Projectile.h"
#include "WeaponTripMine.h"
#include "DeployedCharge.h"
#include "Weapon.h"
#include "WeaponDetPack.h"


CLASS_DECLARATION( jkxWeapon, jkxWeaponTripMine )
END_CLASS

jkxWeapon::fireProfile_t jkxWeaponTripMine::FireProfile( bool alternate ) const {
	return jkxWeaponFire::Profile( jk2::weapon_t::WP_TRIP_MINE, alternate );
}

void jkxWeaponTripMine::ProcessTrigger( bool alternate ) {
	if ( jkxDeployedCharge::CountOwned( owner ) < 16 ) {
		jkxWeapon::ProcessTrigger( alternate );
	}
}

void jkxWeaponTripMine::OnLaunchProjectile( idProjectile *projectile ) {
	jkxWeapon::OnLaunchProjectile( projectile );
	if ( projectile != NULL && cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_DEPLOY_SHOT name=%s role=%d proximity=%d ammo=%d\n", projectile->GetName( ),
						  projectile->spawnArgs.GetInt( "deploy" ), int( projectile->spawnArgs.GetBool( "proximity" ) ),
						  TotalAmmoCount( ) );
	}
}
