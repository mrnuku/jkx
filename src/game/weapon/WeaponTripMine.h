#pragma once

#include "WeaponE11.h"

class jkxWeaponTripMine : public jkxWeaponE11 {
public:
	CLASS_PROTOTYPE( jkxWeaponTripMine );

protected:
	fireProfile_t FireProfile( bool alternate ) const override;
	void ProcessTrigger( bool alternate ) override;
	void OnLaunchProjectile( idProjectile *projectile ) override;
};
