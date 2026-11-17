#pragma once

class jkxWeaponE11 : public rvWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponE11 );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

protected:
	struct fireProfile_t {
		float spread;
		int	  cadence;
		int	  cost;
		int	  projectiles = 1;
	};

	virtual fireProfile_t FireProfile( bool alternate ) const;
	virtual void ProcessTrigger( bool alternate );

	virtual void CancelTrigger( ) {
	}

	void FireShot( bool alternate, const fireProfile_t &profile, float power = 1.0f );

private:
	stateResult_t State_Raise( const stateParms_t &parms );
	stateResult_t State_Lower( const stateParms_t &parms );
	stateResult_t State_Idle( const stateParms_t &parms );
	CLASS_STATES_PROTOTYPE( jkxWeaponE11 );

	bool shotAnimating = false;
};
