// Copyright (C) 2026 JKX
#pragma once

class jkxWorldTarget : public idTarget {
public:
	CLASS_PROTOTYPE( jkxWorldTarget );
	void Spawn( );

private:
	bool firing = false;

	void Event_Activate( idEntity *activator );
	void Event_Fire( idEntity *activator );
	void Schedule( int deadline, idEntity *activator );
	bool UseBehavior( bool *started = NULL );
	void UseAction( const char *type, idEntity *activator );
	void UseCounter( idEntity *activator, int flags );
	void ChangeParms( idEntity &activator, bool spawning );
	void UseRelay( idEntity *activator, int flags );
	void FireRelay( idEntity *activator, int flags );
	void FireTimer( idEntity *activator );
	void UseRandom( idEntity *activator, int flags );
	void FireRandom( idEntity *activator, bool randomUse );
	void FireGroup( idEntity *activator, const char *key = "source_target" );
};
