// Copyright (C) 2026 JKX
#pragma once

#include "Weapon.h"

class jkxWeaponBowcaster : public jkxWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponBowcaster );

	int ChargeStart( ) const override {
		return PresentedChargeStart( );
	}

	void CleanupWeapon( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

protected:
	void ProcessTrigger( bool altFire ) override;
	void CancelTrigger( ) override;
	void OnLaunchProjectile( idProjectile *projectile ) override;

private:
	bool resumeCharge = false;
};
