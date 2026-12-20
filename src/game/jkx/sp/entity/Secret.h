#pragma once

class jkxSecret : public idTarget {
public:
	CLASS_PROTOTYPE( jkxSecret );
	void Spawn( );

private:
	void Event_Activate( idEntity *activator );
};
