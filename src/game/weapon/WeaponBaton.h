#pragma once

class rvWeaponJKXBaton : public rvWeapon {
public:
	CLASS_PROTOTYPE( rvWeaponJKXBaton );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	void Strike( );
	stateResult_t State_Raise( const stateParms_t &parms );
	stateResult_t State_Lower( const stateParms_t &parms );
	stateResult_t State_Idle( const stateParms_t &parms );
	CLASS_STATES_PROTOTYPE( rvWeaponJKXBaton );

	bool shotAnimating = false;
};
