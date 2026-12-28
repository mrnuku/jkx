// Copyright (C) 2026 JKX
#pragma once
#include "../../weapon/Weapon.h"

class jkxWeaponConcussion : public jkxWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponConcussion );

protected:
	void ProcessTrigger( bool altFire ) override;
};
