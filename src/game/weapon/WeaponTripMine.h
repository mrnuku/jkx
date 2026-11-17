#pragma once

#include "WeaponE11.h"

class rvWeaponJKXTripMine : public rvWeaponJKXE11 {
public:
	CLASS_PROTOTYPE( rvWeaponJKXTripMine );

protected:
	fireProfile_t FireProfile( bool alternate ) const override;
	void ProcessTrigger( bool alternate ) override;
	void OnLaunchProjectile( idProjectile *projectile ) override;
};
