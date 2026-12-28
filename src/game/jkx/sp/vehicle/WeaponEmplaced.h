// Copyright (C) 2026 JKX
#pragma once

#include "../../../vehicle/VehicleStatic.h"

class jkxWeaponEmplaced : public rvVehicleWeapon {
public:
	CLASS_PROTOTYPE( jkxWeaponEmplaced );

	void Spawn( );
	void Load( idActor &driver );
	void RunPostPhysics( ) override;
	bool Fire( ) override;
	bool GetNominalShotRay( idVec3 &muzzle, idVec3 &forward ) const;
};
