#include "WeaponFire.h"
#pragma once

class jkxWeapon : public rvWeapon {
public:
	CLASS_PROTOTYPE( jkxWeapon );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

	// The derived weapons retain their own SP save and presentation choices.
	int NetworkChargeStart( ) const {
		return weaponChargeTime;
	}

	void ReconcileCharge( int start, int commandTime ) {
		if ( weaponChargeTime < 0 || commandTime < weaponChargeTime ) {
			return;
		}
		if ( start < 0 ) {
			CancelTrigger( );
		} else {
			weaponChargeTime = start;
		}
	}

protected:
	int weaponChargeTime = -1;
	using fireProfile_t = jkx::weaponFireProfile_t;

	virtual fireProfile_t FireProfile( bool altFire ) const;
	virtual void ProcessTrigger( bool altFire );

	virtual void CancelTrigger( ) {
	}

	void FireShot( bool altFire, const fireProfile_t &profile, float power = 1.0f );

private:
	stateResult_t State_Raise( const stateParms_t &parms );
	stateResult_t State_Lower( const stateParms_t &parms );
	stateResult_t State_Idle( const stateParms_t &parms );
	CLASS_STATES_PROTOTYPE( jkxWeapon );

	bool shotAnimating = false;
};
