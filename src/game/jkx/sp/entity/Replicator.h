#pragma once

class jkxReplicator : public idEntity {
public:
	CLASS_PROTOTYPE( jkxReplicator );
	void Spawn( );

private:
	void Event_Activate( idEntity *activator );
	void Event_FinishSpawn( );
};
