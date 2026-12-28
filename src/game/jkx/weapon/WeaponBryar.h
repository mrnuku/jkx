// Copyright (C) 2026 JKX
#pragma once
#include "TriggerPolicy.h"

class jkxWeaponBryar : public rvWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponBryar );

	int ChargeStart( ) const override;

	void ReceiveCharge( int start ) {
		remoteChargeTime = start;
	}

	void ReconcileCharge( int start, int commandTime ) {
		const jkx::chargeUpdate_t update = jkx::ChargeUpdate( weaponChargeTime, start, commandTime );
		if ( update == jkx::chargeUpdate_t::Cancel ) {
			CancelCharge( );
		} else if ( update == jkx::chargeUpdate_t::Accept ) {
			weaponChargeTime = start;
		}
	}

	void Spawn( );
	void CleanupWeapon( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	void CancelCharge( );
	void FireBryarPistol( bool altFire, int charge, float impactCharge = 0.0f );
	stateResult_t State_Raise( const stateParms_t &parms );
	stateResult_t State_Lower( const stateParms_t &parms );
	stateResult_t State_Idle( const stateParms_t &parms );
	CLASS_STATES_PROTOTYPE( jkxWeaponBryar );

	int	 weaponChargeTime  = -1;
	int	 remoteChargeTime  = -1;
	bool requireAltRelease = false;
	bool shotAnimating	   = false;
	bool resumeCharge	   = false;
};
