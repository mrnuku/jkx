#pragma once

#include "Weapon.h"

class jkxWeaponRepeater : public jkxWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponRepeater );

protected:
	fireProfile_t FireProfile( bool alternate ) const override;
	void OnLaunchProjectile( idProjectile *projectile ) override;
};
