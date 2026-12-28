// Copyright (C) 2026 JKX
#pragma once

#include "../../weapon/Weapon.h"

class jkxWeaponE11 final : public jkxWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponE11 );
	void Spawn( );

protected:
	fireProfile_t FireProfile( bool altFire ) const override;
	void ProcessTrigger( bool altFire ) override;
};
