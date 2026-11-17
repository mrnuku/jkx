#pragma once

class idJKXFloorStation : public idEntity {
public:
	CLASS_PROTOTYPE( idJKXFloorStation );
	void Spawn( );

private:
	void Event_Use( idEntity *activator );
	void Event_Stop( );
};
