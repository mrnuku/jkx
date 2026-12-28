// Copyright (C) 2026 JKX
#pragma once

#include "Weapon.h"

class jkxWeaponThermal : public jkxWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponThermal );

	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void RiderTriggerJK3SP( const idMat3 &axis, bool enabled, bool attack, bool alternate );

	bool ChargeAlternate( ) const {
		return chargeAlternate;
	}

protected:
	fireProfile_t FireProfile( bool altFire ) const override;
	void ProcessTrigger( bool altFire ) override;
	void CancelTrigger( ) override;
	void OnLaunchProjectile( idProjectile *projectile ) override;

private:
	void FireThermalDetonator( );

	bool chargeAlternate = false;
	int	 throwTime		  = 0;
};
