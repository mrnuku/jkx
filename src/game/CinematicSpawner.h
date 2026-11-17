#pragma once

class idTarget_JKXCinematicSpawner : public idTarget {
public:
	CLASS_PROTOTYPE( idTarget_JKXCinematicSpawner );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	void Event_Activate( idEntity *activator );

	bool spawned;
};
