#pragma once

#include "Weapon.h"

class jkxWeaponDisruptor : public jkxWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponDisruptor );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

protected:
	fireProfile_t FireProfile( bool alternate ) const override;
	void ProcessTrigger( bool alternate ) override;
	void CancelTrigger( ) override;

private:
	void ReleaseCharge( );
	int chargeStart = -1;
};
