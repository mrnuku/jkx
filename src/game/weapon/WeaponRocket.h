#pragma once

#include "WeaponE11.h"

class rvWeaponJKXRocket : public rvWeaponJKXE11 {
public:
	CLASS_PROTOTYPE( rvWeaponJKXRocket );

	void Think( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

protected:
	fireProfile_t FireProfile( bool alternate ) const override;
	void OnLaunchProjectile( idProjectile *projectile ) override;

private:
	static constexpr int LOCK_FULL_MSEC	 = 1200;
	static constexpr int LOCK_WEDGE_MSEC = LOCK_FULL_MSEC / 8;

	bool IsLockCandidate( const idEntity *target ) const;
	void UpdateLock( );
	void ClearLock( );

	idEntityPtr<idEntity> lockTarget;
	int					  lockMsec	   = 0;
	int					  lockSeenTime = 0;
};
