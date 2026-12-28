// Copyright (C) 2026 JKX
#pragma once

class jkxRelay : public idTarget {
public:
	CLASS_PROTOTYPE( jkxRelay );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	int	 nextUse;
	bool firing;

	void Event_Activate( idEntity *activator );
	void Event_UseGo( idEntity *activator );
	void Event_Checkpoint( int frame );
};
