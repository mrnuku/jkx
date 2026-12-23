#pragma once

class jkxVehicleSpawner : public idEntity {
public:
	CLASS_PROTOTYPE( jkxVehicleSpawner );

	void Spawn( );

private:
	void Event_Activate( idEntity *activator );
	void Event_Create( );
};
