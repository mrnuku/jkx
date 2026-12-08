#pragma once

#include "Weapon.h"

class jkxWeaponDEMP2 : public jkxWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponDEMP2 );

	int ChargeStart( ) const override {
		return weaponChargeTime;
	}

	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

protected:
	fireProfile_t FireProfile( bool altFire ) const override;
	void ProcessTrigger( bool altFire ) override;
	void CancelTrigger( ) override;
	void OnLaunchProjectile( idProjectile *projectile ) override;

private:
	int weaponChargeTime = -1;
	int firingCharge = 0;
};
