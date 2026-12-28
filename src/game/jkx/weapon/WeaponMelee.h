// Copyright (C) 2026 JKX
#pragma once

class jkxWeaponMelee : public rvWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponMelee );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	static void PunchJK3MP( idEntity &attacker, const idVec3 &eye, const idMat3 &axis, int punch );
	static bool Melee( idEntity &attacker, const idVec3 &muzzle, const idVec3 &direction, bool alternate );

	int ActivePunch( ) const;
	void ReceivePunch( int punch, int deadline );

private:
	int punchDeadline = 0;
	int punchNumber	  = 0;
	void FireMeleeJK3MP( bool alternate );
	stateResult_t State_Idle( const stateParms_t &parms );
	CLASS_STATES_PROTOTYPE( jkxWeaponMelee );
};
