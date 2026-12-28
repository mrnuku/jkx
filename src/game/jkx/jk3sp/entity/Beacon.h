// Copyright (C) 2026 JKX
#pragma once

class jkxBeacon : public idEntity {
public:
	CLASS_PROTOTYPE( jkxBeacon );
	void Spawn( );
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;

private:
	void Event_Activate( idEntity *activator );
	void Event_Animate( int deadline );
	void Deploy( );
	void SetFrame( int frame );
	void StartSignal( );
};
