// Copyright (C) 2026 JKX
#include "WeaponFire.h"
#pragma once
#include "TriggerPolicy.h"

class jkxWeapon : public rvWeapon {
public:
	CLASS_PROTOTYPE( jkxWeapon );

	bool ShotCooldown( ) const {
		return shotDeadline == nextAttackTime && shotDeadline > 0;
	}

	bool AlternateShot( ) const {
		return alternateShot;
	}

	void ReceiveShot( int deadline, bool alternate );

	static bool ReplicatesShot( int slot ) {
		return slot >= 8 && slot <= 11;
	}

	void Spawn( );
	void CleanupWeapon( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

	// The derived weapons retain their own SP save and presentation choices.
	int NetworkChargeStart( ) const {
		return weaponChargeTime;
	}

	void ReceiveCharge( int start ) {
		remoteChargeTime = start;
	}

	void ReconcileCharge( int start, int commandTime ) {
		const jkx::chargeUpdate_t update = jkx::ChargeUpdate( weaponChargeTime, start, commandTime );
		if ( update == jkx::chargeUpdate_t::Cancel ) {
			CancelTrigger( );
		} else if ( update == jkx::chargeUpdate_t::Accept ) {
			weaponChargeTime = start;
		}
	}

protected:
	int PresentedChargeStart( ) const;
	int	 remoteChargeTime = -1;
	bool alternateShot = false;
	void PlayShot( bool altFire );
	virtual void PresentRemoteShot( bool altFire );
	int weaponChargeTime = -1;
	using fireProfile_t = jkx::weaponFireProfile_t;

	virtual fireProfile_t FireProfile( bool altFire ) const;
	virtual void ProcessTrigger( bool altFire );

	virtual void CancelTrigger( ) {
	}

	void FireShot( bool altFire, const fireProfile_t &profile, float power = 1.0f );

private:
	int	 shotDeadline	= 0;
	int	 remoteDeadline = 0;
	bool pendingShot	= false;

	stateResult_t State_Raise( const stateParms_t &parms );
	stateResult_t State_Lower( const stateParms_t &parms );
	stateResult_t State_Idle( const stateParms_t &parms );
	CLASS_STATES_PROTOTYPE( jkxWeapon );

	bool shotAnimating = false;
};
