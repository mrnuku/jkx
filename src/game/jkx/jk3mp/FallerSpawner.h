// Copyright (C) 2026 JKX
#pragma once

class jkxFallerSpawner : public idEntity {
public:
	CLASS_PROTOTYPE( jkxFallerSpawner );
	void Spawn( );

private:
	void Schedule( );
	void Event_Create( );
	void Event_Use( idEntity *activator );
};
