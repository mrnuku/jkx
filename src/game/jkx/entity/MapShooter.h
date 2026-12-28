// Copyright (C) 2026 JKX
#pragma once

class jkxMapShooter : public idEntity {
public:
	CLASS_PROTOTYPE( jkxMapShooter );
	void Spawn( );

private:
	idEntityPtr<idEntity> enemy;

	void Event_Finish( );
	void Event_Use( idEntity *activator );
	void FireBlaster( );
};
