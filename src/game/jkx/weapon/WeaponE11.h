#pragma once

#include "Weapon.h"

class jkxWeaponE11 final : public jkxWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponE11 );

protected:
	fireProfile_t FireProfile( bool alternate ) const override;
};
