#pragma once

class jkxFloorStation : public idEntity {
public:
	CLASS_PROTOTYPE( jkxFloorStation );
	void Spawn( );

private:
	void Event_Use( idEntity *activator );
	void Event_Stop( );
};
