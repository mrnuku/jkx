#pragma once

class jkxMouseSpawner : public idEntity {
public:
	CLASS_PROTOTYPE( jkxMouseSpawner );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	void Event_Activate( idEntity *activator );

	idEntityPtr<jkxMouseDroid> liveMouse;
};
