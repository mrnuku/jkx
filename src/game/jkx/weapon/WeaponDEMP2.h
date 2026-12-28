// Copyright (C) 2026 JKX
#pragma once

#include "Weapon.h"

class jkxWeaponDEMP2 : public jkxWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponDEMP2 );

	int ChargeStart( ) const override {
		return PresentedChargeStart( );
	}

	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

protected:
	fireProfile_t FireProfile( bool altFire ) const override;
	void ProcessTrigger( bool altFire ) override;
	void CancelTrigger( ) override;
	void OnLaunchProjectile( idProjectile *projectile ) override;

private:
	int firingCharge = 0;
	bool tapFire	  = false;
};
