#pragma once

class idJKXMouseSpawner : public idEntity {
public:
	CLASS_PROTOTYPE( idJKXMouseSpawner );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	void Event_Activate( idEntity *activator );

	idEntityPtr<idJKXMouseDroid> liveMouse;
};
