#pragma once

class jkxNPCSpawner : public idEntity {
public:
	CLASS_PROTOTYPE( jkxNPCSpawner );
	void Spawn( );

private:
	void Event_Create( );
	void Event_Use( idEntity *activator );
	bool SeenByPlayerZero( );
	int remaining = 0;
};
