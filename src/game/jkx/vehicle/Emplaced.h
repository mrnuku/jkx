#pragma once

#include "../../vehicle/VehicleStatic.h"

class jkxEmplaced : public rvVehicleStatic {
public:
	CLASS_PROTOTYPE( jkxEmplaced );

	void Spawn( );
	int AddDriver( int position, idActor *driver ) override;
	void SetInput( int position, const usercmd_t &cmd, const idAngles &angles ) override;
	void GetEyePosition( int position, idVec3 &origin, idMat3 &axis ) override;
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 float damageScale, int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	bool GetNominalShotRay( idVec3 &origin, idVec3 &forward );
	void SetPowered( bool powered );

private:
	void Event_Mount( idEntity *activator );
};
