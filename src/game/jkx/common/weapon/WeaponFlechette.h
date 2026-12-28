// Copyright (C) 2026 JKX
#pragma once

#include "../../weapon/Weapon.h"

class jkxWeaponFlechette : public jkxWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponFlechette );

protected:
	fireProfile_t FireProfile( bool altFire ) const override;
	void OnLaunchProjectile( idProjectile *projectile ) override;
};
