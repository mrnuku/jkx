#pragma once

class jkxWeaponMelee : public rvWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponMelee );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	static bool Melee( idActor &attacker, const idVec3 &muzzle, const idVec3 &direction, bool alternate );

private:
	stateResult_t State_Idle( const stateParms_t &parms );
	CLASS_STATES_PROTOTYPE( jkxWeaponMelee );
};
