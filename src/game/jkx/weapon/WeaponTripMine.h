#pragma once

#include "Weapon.h"

class jkxWeaponTripMine : public jkxWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponTripMine );

protected:
	fireProfile_t FireProfile( bool altFire ) const override;
	void ProcessTrigger( bool altFire ) override;
	void OnLaunchProjectile( idProjectile *projectile ) override;
};
