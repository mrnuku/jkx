#include "WeaponFire.h"
#pragma once

class jkxWeapon : public rvWeapon {
public:
	CLASS_PROTOTYPE( jkxWeapon );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

protected:
	using fireProfile_t = jkx::weaponFireProfile_t;

	virtual fireProfile_t FireProfile( bool alternate ) const;
	virtual void ProcessTrigger( bool alternate );

	virtual void CancelTrigger( ) {
	}

	void FireShot( bool alternate, const fireProfile_t &profile, float power = 1.0f );

private:
	stateResult_t State_Raise( const stateParms_t &parms );
	stateResult_t State_Lower( const stateParms_t &parms );
	stateResult_t State_Idle( const stateParms_t &parms );
	CLASS_STATES_PROTOTYPE( jkxWeapon );

	bool shotAnimating = false;
};
