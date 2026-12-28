// Copyright (C) 2026 JKX
#pragma once

class jkxVehicleMine : public idProjectile {
public:
	CLASS_PROTOTYPE( jkxVehicleMine );

	void Launch( const idVec3 &start, const idVec3 &dir, const idVec3 &pushVelocity, float timeSinceFire = 0.0f,
				 float dmgPower = 1.0f ) override;
	void Think( ) override;

private:
	idEntityPtr<idEntity> carrier;
	bool				  armed = false;
	void Event_Arm( );
	void Event_TouchMine( idEntity *other, trace_t *trace );
};
