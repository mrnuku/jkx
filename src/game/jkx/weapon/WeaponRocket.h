// Copyright (C) 2026 JKX
#pragma once

#include "Weapon.h"

class jkxWeaponRocket : public jkxWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponRocket );

	void Think( ) override;

	static bool BreakLockJK3MP( const idEntity *target );
	static bool FriendlyLockMP( const idPlayer &viewer, const idEntity &target, bool display );

	const idEntity *LockTarget( ) const {
		return IsLockCandidate( lockTarget.GetEntity( ) ) ? lockTarget.GetEntity( ) : NULL;
	}

	int LockTime( ) const {
		return IsLockCandidate( lockTarget.GetEntity( ) ) ? lockMsec : 0;
	}

	// ShouldSecondaryFire uses the last valid start on a miss, while
	// UpdateRocketLockMP deliberately freezes the displayed wedges.
	int BotLockTimeMP( int now ) const {
		return lockTarget.GetEntity( ) && rocketLockTime > 0 ? now - rocketLockTime : 0;
	}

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

	int					  rocketLockTime = 0;
	idEntityPtr<idEntity> lockTarget;
	int					  lockMsec	   = 0;
	int					  lockSeenTime = 0;
};
