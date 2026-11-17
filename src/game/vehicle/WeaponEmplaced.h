#pragma once

#include "VehicleStatic.h"

class jkxWeaponEmplaced : public rvVehicleWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponEmplaced );

	void Spawn( );
	void RunPostPhysics( ) override;
	bool Fire( ) override;
	bool GetNominalShotRay( idVec3 &muzzle, idVec3 &forward ) const;
};
