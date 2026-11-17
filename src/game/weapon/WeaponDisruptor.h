#pragma once

#include "WeaponE11.h"

class rvWeaponJKXDisruptor : public rvWeaponJKXE11 {
public:
	CLASS_PROTOTYPE( rvWeaponJKXDisruptor );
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
