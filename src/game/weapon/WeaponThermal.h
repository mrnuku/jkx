#pragma once

#include "WeaponE11.h"

class rvWeaponJKXThermal : public rvWeaponJKXE11 {
public:
	CLASS_PROTOTYPE( rvWeaponJKXThermal );

	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

protected:
	fireProfile_t FireProfile( bool alternate ) const override;
	void ProcessTrigger( bool alternate ) override;
	void CancelTrigger( ) override;
	void OnLaunchProjectile( idProjectile *projectile ) override;

private:
	void Throw( );
	int	 chargeStart	 = -1;
	bool chargeAlternate = false;
	int	 firingUnits	 = 0;
};
