// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../Weapon.h"
#include "../../Projectile.h"
#include "WeaponTripMine.h"
#include "DeployedCharge.h"
#include "Weapon.h"
#include "WeaponDetPack.h"


CLASS_DECLARATION( jkxWeapon, jkxWeaponTripMine )
END_CLASS

jkxWeapon::fireProfile_t jkxWeaponTripMine::FireProfile( bool altFire ) const {
	// Det packs inherit the launcher but use their own timer in Siege.
	return jkxWeapon::FireProfile( altFire );
}

void jkxWeaponTripMine::OnLaunchProjectile( idProjectile *projectile ) {
	jkxWeapon::OnLaunchProjectile( projectile );
	if ( projectile != NULL && cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_DEPLOY_SHOT name=%s role=%d proximity=%d ammo=%d\n", projectile->GetName( ),
						  projectile->spawnArgs.GetInt( "deploy" ), int( projectile->spawnArgs.GetBool( "proximity" ) ),
						  TotalAmmoCount( ) );
	}
}
