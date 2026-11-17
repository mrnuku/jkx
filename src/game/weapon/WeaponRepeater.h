#pragma once

#include "WeaponE11.h"

class rvWeaponJKXRepeater : public rvWeaponJKXE11 {
public:
	CLASS_PROTOTYPE( rvWeaponJKXRepeater );

protected:
	fireProfile_t FireProfile( bool alternate ) const override;
	void OnLaunchProjectile( idProjectile *projectile ) override;
};
