#pragma once

#include "Weapon.h"

class jkxWeaponFlechette : public jkxWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponFlechette );

protected:
	fireProfile_t FireProfile( bool alternate ) const override;
	void OnLaunchProjectile( idProjectile *projectile ) override;
};
