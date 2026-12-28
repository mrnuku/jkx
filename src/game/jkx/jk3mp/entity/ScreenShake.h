// Copyright (C) 2026 JKX
#pragma once

class jkxScreenShake : public idTarget {
public:
	CLASS_PROTOTYPE( jkxScreenShake );
	static void Send( idEntity &source, int event, const idVec3 &origin, float intensity, int duration, bool global );
	static void Receive( const idEntity &source, const idBitMsg &msg );
	bool ClientReceiveEvent( int event, int time, const idBitMsg &msg ) override;

private:
	enum {
		EVENT_SCREENSHAKE = idTarget::EVENT_MAXEVENTS
	};

	void Event_Activate( idEntity *activator );
};
