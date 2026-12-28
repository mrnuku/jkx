// Copyright (C) 2026 JKX
#pragma once

#include "../../../vehicle/VehicleStatic.h"

class jkxEmplaced : public rvVehicleStatic {
public:
	CLASS_PROTOTYPE( jkxEmplaced );

	void Spawn( );
	bool EWeb( ) const;
	bool CanDismount( ) const;
	bool CanMount( const idActor &driver ) const;
	int AddDriver( int position, idActor *driver ) override;
	bool RemoveDriver( int position, bool force = false ) override;
	bool FindClearExitPoint( int pos, idVec3 &origin, idMat3 &axis ) const override;
	void SetInput( int position, const usercmd_t &cmd, const idAngles &angles ) override;
	void GetEyePosition( int position, idVec3 &origin, idMat3 &axis ) override;
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 float damageScale, int location ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	bool GetNominalShotRay( idVec3 &origin, idVec3 &forward );
	void SetPowered( bool powered );

private:
	void PositionEWebUser( idActor &driver, const idAngles &angles );
	void Event_Blow( );
	void Event_Smoke( );
	void Event_Mount( idEntity *activator );
};
