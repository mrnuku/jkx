#pragma once

#include "WeaponTripMine.h"

class rvWeaponJKXDetPack : public rvWeaponJKXTripMine {
public:
	CLASS_PROTOTYPE( rvWeaponJKXDetPack );

	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

protected:
	void ProcessTrigger( bool alternate ) override;

private:
	bool remoteAnimating = false;
};
