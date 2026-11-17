#pragma once

#include "WeaponE11.h"

class rvWeaponJKXFlechette : public rvWeaponJKXE11 {
public:
	CLASS_PROTOTYPE( rvWeaponJKXFlechette );

protected:
	fireProfile_t FireProfile( bool alternate ) const override;
	void OnLaunchProjectile( idProjectile *projectile ) override;
};
