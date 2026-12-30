// Copyright (C) 2026 JKX
#pragma once

class jkxCinematicSpawner : public idTarget {
public:
	CLASS_PROTOTYPE( jkxCinematicSpawner );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	void Event_Activate( idEntity *activator );
	void Event_SpawnAttempt( const char *selected );
	void Event_BeginSpawn( const char *selected, int reserved, const char *alias );
	void FinishSpawn( bool finalUse );

	bool spawned;
};
