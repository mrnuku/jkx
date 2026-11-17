#pragma once

#include "WeaponTripMine.h"

class jkxWeaponDetPack : public jkxWeaponTripMine {
public:
	CLASS_PROTOTYPE( jkxWeaponDetPack );

	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

protected:
	void ProcessTrigger( bool alternate ) override;

private:
	bool remoteAnimating = false;
};
