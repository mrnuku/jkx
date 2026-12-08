#pragma once

#include "Weapon.h"

class jkxWeaponDisruptor : public jkxWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponDisruptor );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

protected:
	fireProfile_t FireProfile( bool altFire ) const override;
	void ProcessTrigger( bool altFire ) override;
	void CancelTrigger( ) override;

private:
	void DisruptorAltFire( );
	int weaponChargeTime = -1;
};
