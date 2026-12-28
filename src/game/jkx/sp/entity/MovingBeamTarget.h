// Copyright (C) 2026 JKX
#pragma once

class jkxMovingBeamTarget : public idEntity {
public:
	CLASS_PROTOTYPE( jkxMovingBeamTarget );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Think( ) override;
	idVec3 BeamOrigin( ) const;

private:
	void Event_Start( );
	void Event_BeginMoving( );
	void Event_Activate( idEntity *activator );
	void BeginLeg( );
	bool ValidatePath( ) const;
	int FollowingCorner( int corner ) const;
	idVec3 CornerOrigin( int corner ) const;
	int CornerDuration( int from, int to ) const;

	int	   nextCorner  = 0;
	int	   legStart	   = 0;
	int	   legDuration = 0;
	idVec3 legFrom	   = vec3_origin;
	idVec3 legTo	   = vec3_origin;
	bool   dispatching = false;
};
