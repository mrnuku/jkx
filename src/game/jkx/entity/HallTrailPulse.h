// Copyright (C) 2026 JKX
#pragma once
#include "ExplosionTrail.h"

class jkxHallTrailPulse : public idEntity {
public:
	CLASS_PROTOTYPE( jkxHallTrailPulse );

	void Start( idEntity *source, const idVec3 &origin, const idVec3 &heading );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	void Event_Tick( );
	void Impact( const trace_t &hit );
	void DamageAt( const idVec3 &position );

	idEntityPtr<idEntity> emitter;
	idVec3				  start		 = vec3_origin;
	idVec3				  direction	 = vec3_zero;
	idVec3				  previous	 = vec3_origin;
	int					  startTime	 = 0;
	int					  nextSample = jkx::TRAIL_PULSE_INTERVAL;
};
