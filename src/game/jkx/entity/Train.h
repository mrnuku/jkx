// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
idEntity *BoundTrainModel( idEntity &owner );
void SyncTrainVisibility( idEntity &owner );
}

class jkxTrain : public idMover {
public:
	CLASS_PROTOTYPE( jkxTrain );
	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	bool CrushBlocker( idEntity *obstacle );

private:
	idList<idEntityPtr<idEntity>> corners;
	int							  nextCorner  = 0;
	bool						  closed	  = false;
	bool						  dispatching = false;
	// Server-only state for InitMover's multiplayer binary use callback.
	idVec3 legStart;
	idVec3 legEnd;
	int	   legTime	   = 0;
	int	   legDuration = 0;
	bool   reversing   = false;

	void Event_SetupTrainTargets( );
	void Event_Activate( idEntity *activator );
	void Event_UseTrain( idEntity *activator );
	void Event_BlockedTeam( idEntity *part, idEntity *obstacle );
	void Event_BlockedPart( idEntity *obstacle );
	void Event_ReachedTrain( );
	void Event_EndTurn( );
	void Event_BeginMoving( const idVec3 &delta, int duration );
	void StartLeg( const idVec3 &delta, int duration, bool delayed );
	void SetLeg( const idVec3 &from, const idVec3 &delta, int duration, int startTime, bool linear );
	void TurnTrain( const idVec3 &delta, int flags );
	idEntity *FindCorner( const char *target ) const;
};
