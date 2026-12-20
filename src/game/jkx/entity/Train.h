#pragma once

class jkxTrain : public idMover {
public:
	CLASS_PROTOTYPE( jkxTrain );
	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;

private:
	idList<idEntityPtr<idEntity>> corners;
	int							  nextCorner  = 0;
	bool						  closed	  = false;
	bool						  dispatching = false;

	void Event_SetupTrainTargets( );
	void Event_Activate( idEntity *activator );
	void Event_ReachedTrain( );
	void Event_EndTurn( );
	void Event_BeginMoving( const idVec3 &delta, int duration );
	void StartLeg( const idVec3 &delta, int duration, bool delayed );
	void TurnTrain( const idVec3 &delta, int flags );
	idEntity *FindCorner( const char *target ) const;
};
