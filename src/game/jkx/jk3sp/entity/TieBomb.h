// Copyright (C) 2026 JKX
#pragma once

class jkxTieBomb : public idEntity {
public:
	CLASS_PROTOTYPE( jkxTieBomb );
	~jkxTieBomb( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Launch( idEntity &ship, const idVec3 &base, const idVec3 &velocity );
	void ThrowSP( const idVec3 &velocity );
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;

private:
	void Event_RunObject( int deadline );
	void Event_TrailPulse( int interval, int stopTime );
	void Event_StopTrail( );
	void TouchTieBomb( const trace_t &trace );

	rvPhysics_Particle	  body;
	idEntityPtr<idEntity> carrier;
	idVec3				  trBase   = vec3_origin;
	int					  trTime   = 0;
	idAngles			  angles   = ang_zero;
	idAngles			  spin	   = ang_zero;
	int					  spinTime = 0;
	bool				  exploded = false;
};

namespace jkx {
bool FlybyBomb( idEntity &owner, const idVec3 &origin, const idVec3 &velocity );
} // namespace jkx
