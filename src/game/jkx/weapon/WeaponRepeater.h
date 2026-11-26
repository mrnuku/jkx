#pragma once

#include "WeaponE11.h"

class jkxWeaponRepeater : public jkxWeaponE11 {
public:
	CLASS_PROTOTYPE( jkxWeaponRepeater );

protected:
	fireProfile_t FireProfile( bool alternate ) const override;
	void OnLaunchProjectile( idProjectile *projectile ) override;
};
