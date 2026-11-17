#pragma once

class rvWeaponJKXBryar : public rvWeapon {
public:
	CLASS_PROTOTYPE( rvWeaponJKXBryar );

	int JKXChargeStart( ) const override {
		return chargeStart;
	}

	void Spawn( );
	void CleanupWeapon( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	void CancelCharge( );
	void FireShot( bool alternate, int charge, float impactCharge = 0.0f );
	stateResult_t State_Raise( const stateParms_t &parms );
	stateResult_t State_Lower( const stateParms_t &parms );
	stateResult_t State_Idle( const stateParms_t &parms );
	CLASS_STATES_PROTOTYPE( rvWeaponJKXBryar );

	int	 chargeStart	   = -1;
	bool requireAltRelease = false;
	bool shotAnimating	   = false;
	bool resumeCharge	   = false;
};
