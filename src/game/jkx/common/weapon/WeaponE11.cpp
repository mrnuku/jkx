// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../Weapon.h"
#include "WeaponE11.h"

CLASS_DECLARATION( jkxWeapon, jkxWeaponE11 )
END_CLASS

jkxWeaponE11::fireProfile_t jkxWeaponE11::FireProfile( bool altFire ) const {
	return jkxWeaponFire::Profile( *owner, jkx::weapon_t::WP_BLASTER, altFire );
}

// PM_Weapon carries the final partial movement tick into the next shot.
void jkxWeaponE11::ProcessTrigger( bool altFire ) {
	if ( gameLocal.time < nextAttackTime || ( !altFire && !wsfl.attack ) ) {
		return;
	}
	const int			previousDeadline = nextAttackTime;
	const fireProfile_t profile			 = FireProfile( altFire );
	const int			ammo			 = AmmoAvailable( );
	if ( ammo < 0 || ammo >= profile.energyPerShot ) {
		FireShot( altFire, profile );
		if ( nextAttackTime > gameLocal.time && previousDeadline > gameLocal.previousTime ) {
			nextAttackTime -= gameLocal.time - previousDeadline;
		}
		return;
	}

	// EV_NOAMMO / CG_OutOfAmmoChange. An alternate shot needs two cells even
	// when the reserve can still fire one primary shot.
	nextAttackTime = gameLocal.time + 500;
	jkxWeaponFire::OutOfAmmoChange( *owner, jkx::weapon_t::WP_BLASTER );
}

void jkxWeaponE11::Spawn( ) {
	lowAmmo = 15;
}
