// Copyright (C) 2026 JKX
#pragma once

class jkxArenaTurretHead : public idEntity {
public:
	CLASS_PROTOTYPE( jkxArenaTurretHead );
	void Spawn( );
	void SetPose( const idAngles &angles, int currentHealth );
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 float damageScale, int location ) override;
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;

private:
	idAngles pose = ang_zero;
};
