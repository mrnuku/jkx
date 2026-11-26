#pragma once

#include "WeaponE11.h"

class jkxWeaponFlechette : public jkxWeaponE11 {
public:
	CLASS_PROTOTYPE( jkxWeaponFlechette );

protected:
	fireProfile_t FireProfile( bool alternate ) const override;
	void OnLaunchProjectile( idProjectile *projectile ) override;
};
