#pragma once

#include "WeaponE11.h"

class jkxWeaponDEMP2 : public jkxWeaponE11 {
public:
	CLASS_PROTOTYPE( jkxWeaponDEMP2 );

	int ChargeStart( ) const override {
		return chargeStart;
	}

	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

protected:
	fireProfile_t FireProfile( bool alternate ) const override;
	void ProcessTrigger( bool alternate ) override;
	void CancelTrigger( ) override;
	void OnLaunchProjectile( idProjectile *projectile ) override;

private:
	int chargeStart	 = -1;
	int firingCharge = 0;
};
