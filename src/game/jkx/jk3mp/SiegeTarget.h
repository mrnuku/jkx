// Copyright (C) 2026 JKX
#pragma once

class jkxSiegeTarget : public idTarget {
public:
	CLASS_PROTOTYPE( jkxSiegeTarget );
	void Spawn( );
	bool OnRadar( ) const;

private:
	bool firing			= false;
	bool visibleOnRadar = false;
	void SetRadar( bool visible );
	int remaining = 0;

	void Event_Activate( idEntity *activator );
	void UseTargets( idEntity *activator );
};
