#pragma once

class jkxHallTrail : public idTarget {
public:
	CLASS_PROTOTYPE( jkxHallTrail );
	void Spawn( );

private:
	void Event_Link( );
	void Event_Activate( idEntity *activator );
};
