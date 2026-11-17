#pragma once

#include "WeaponE11.h"

class jkxWeaponDisruptor : public jkxWeaponE11 {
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
