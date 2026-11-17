#pragma once

class idJKXHallTrailPulse : public idEntity {
public:
	CLASS_PROTOTYPE( idJKXHallTrailPulse );

	void Start( idEntity *source, const idVec3 &origin, const idVec3 &heading );
	bool BelongsTo( const idEntity *source ) const;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	void Event_Tick( );
	void DamageAt( const idVec3 &position );

	idEntityPtr<idEntity> emitter;
	idVec3				  start		 = vec3_origin;
	idVec3				  direction	 = vec3_zero;
	idVec3				  previous	 = vec3_origin;
	int					  startTime	 = 0;
	int					  nextSample = 50;
};
