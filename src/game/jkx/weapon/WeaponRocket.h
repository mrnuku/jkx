#pragma once

#include "Weapon.h"

class jkxWeaponRocket : public jkxWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponRocket );

	void Think( ) override;

	bool AlternateShot( ) const {
		return alternateShot;
	}

	void ReceiveShot( int deadline, bool alternate );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

protected:
	void ProcessTrigger( bool altFire ) override;
	void CancelTrigger( ) override;
	fireProfile_t FireProfile( bool altFire ) const override;
	void OnLaunchProjectile( idProjectile *projectile ) override;

private:
	static constexpr int LOCK_FULL_MSEC	 = 1200;
	static constexpr int LOCK_WEDGE_MSEC = LOCK_FULL_MSEC / 8;

	bool IsLockCandidate( const idEntity *target ) const;
	void UpdateLock( );
	void UpdateRocketLockMP( );
	void ClearLock( );

	int					  remoteDeadline = 0;
	bool				  pendingShot	 = false;
	bool				  alternateShot	 = false;
	int					  rocketLockTime = 0;
	idEntityPtr<idEntity> lockTarget;
	int					  lockMsec	   = 0;
	int					  lockSeenTime = 0;
};
