// Copyright (C) 2026 JKX
#pragma once

class jkxPlantedBomb : public idEntity {
public:
	CLASS_PROTOTYPE( jkxPlantedBomb );
	void Spawn( );
	void Think( ) override;

private:
	void Event_Activate( idEntity *activator );
	void Arm( );
};
