#pragma once

#include "VehicleStatic.h"

class rvWeaponJKXEmplaced : public rvVehicleWeapon {
public:
	CLASS_PROTOTYPE( rvWeaponJKXEmplaced );

	void Spawn( );
	void RunPostPhysics( ) override;
	bool Fire( ) override;
	bool GetNominalShotRay( idVec3 &muzzle, idVec3 &forward ) const;
};
