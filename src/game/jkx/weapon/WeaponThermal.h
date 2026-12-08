#pragma once

#include "Weapon.h"

class jkxWeaponThermal : public jkxWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponThermal );

	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

protected:
	fireProfile_t FireProfile( bool altFire ) const override;
	void ProcessTrigger( bool altFire ) override;
	void CancelTrigger( ) override;
	void OnLaunchProjectile( idProjectile *projectile ) override;

private:
	void FireThermalDetonator( );
	int	 weaponChargeTime = -1;
	bool chargeAlternate = false;
	int	 firingUnits	 = 0;
};
