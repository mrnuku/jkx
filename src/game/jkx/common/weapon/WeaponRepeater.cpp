// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../Weapon.h"
#include "../../../Projectile.h"
#include "WeaponRepeater.h"
#include "../../weapon/Weapon.h"


CLASS_DECLARATION( jkxWeapon, jkxWeaponRepeater )
END_CLASS

jkxWeapon::fireProfile_t jkxWeaponRepeater::FireProfile( bool altFire ) const {
	return jkxWeaponFire::Profile( *owner, jkx::weapon_t::WP_REPEATER, altFire );
}

void jkxWeaponRepeater::OnLaunchProjectile( idProjectile *projectile ) {
	jkxWeapon::OnLaunchProjectile( projectile );
	if ( projectile == NULL ) {
		return;
	}
	const bool altFire	 = projectile->spawnArgs.GetBool( "repeater_alt" );
	idVec3	   velocity	 = projectile->GetPhysics( )->GetLinearVelocity( );
	jkxWeaponFire::FinishProjectile( *projectile, jkx::weapon_t::WP_REPEATER );
	velocity = projectile->GetPhysics( )->GetLinearVelocity( );
	if ( cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_REPEATER_SHOT %d %d %d %.2f %.2f\n", gameLocal.time, int( altFire ), TotalAmmoCount( ),
						  velocity.Length( ), velocity.z );
	}
}
