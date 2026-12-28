// Copyright (C) 2026 JKX
#pragma once

class jkxAsteroidField : public idEntity {
public:
	CLASS_PROTOTYPE( jkxAsteroidField );
	void Spawn( );

private:
	int CountAsteroids( ) const;
	const idEntity *PickRandomAsteroid( ) const;
	bool SpawnAsteroid( );
	void Event_Populate( );
};
