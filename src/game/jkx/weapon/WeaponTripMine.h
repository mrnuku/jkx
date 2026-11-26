#pragma once

#include "Weapon.h"

class jkxWeaponTripMine : public jkxWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponTripMine );

protected:
	fireProfile_t FireProfile( bool alternate ) const override;
	void ProcessTrigger( bool alternate ) override;
	void OnLaunchProjectile( idProjectile *projectile ) override;
};
