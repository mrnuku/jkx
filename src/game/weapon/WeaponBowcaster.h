#pragma once

#include "WeaponE11.h"

class jkxWeaponBowcaster : public jkxWeaponE11 {
public:
	CLASS_PROTOTYPE( jkxWeaponBowcaster );

	int ChargeStart( ) const override {
		return chargeStart;
	}

	void CleanupWeapon( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

protected:
	void ProcessTrigger( bool alternate ) override;
	void CancelTrigger( ) override;
	void OnLaunchProjectile( idProjectile *projectile ) override;

private:
	int	 chargeStart  = -1;
	bool resumeCharge = false;
};
