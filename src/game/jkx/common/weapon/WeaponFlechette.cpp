// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../Weapon.h"
#include "../../../Projectile.h"
#include "WeaponFlechette.h"
#include "../../weapon/Weapon.h"


CLASS_DECLARATION( jkxWeapon, jkxWeaponFlechette )
END_CLASS

jkxWeapon::fireProfile_t jkxWeaponFlechette::FireProfile( bool altFire ) const {
	return jkxWeaponFire::Profile( *owner, jkx::weapon_t::WP_FLECHETTE, altFire );
}

void jkxWeaponFlechette::OnLaunchProjectile( idProjectile *projectile ) {
	jkxWeapon::OnLaunchProjectile( projectile );
	if ( projectile != NULL && cvarSystem->GetCVarBool( "developer" ) ) {
		const bool	 altFire   = projectile->spawnArgs.GetBool( "flechette_grenade" );
		const idVec3 velocity  = projectile->GetPhysics( )->GetLinearVelocity( );
		gameLocal.Printf( "JKX_FLECHETTE_PROJECTILE %d %d %d %.2f %.2f\n", gameLocal.time, int( altFire ),
						  TotalAmmoCount( ), velocity.Length( ), velocity.z );
	}
}
