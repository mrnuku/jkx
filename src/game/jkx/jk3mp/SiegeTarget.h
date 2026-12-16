#pragma once

class jkxSiegeTarget : public idTarget {
public:
	CLASS_PROTOTYPE( jkxSiegeTarget );
	void Spawn( );

private:
	bool firing			= false;
	bool visibleOnRadar = false;
	bool completed		= false;
	int	 remaining		= 0;

	void Event_Activate( idEntity *activator );
	void UseTargets( idEntity *activator );
};
