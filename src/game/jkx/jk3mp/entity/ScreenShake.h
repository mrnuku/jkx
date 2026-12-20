#pragma once

class jkxScreenShake : public idTarget {
public:
	CLASS_PROTOTYPE( jkxScreenShake );
	bool ClientReceiveEvent( int event, int time, const idBitMsg &msg ) override;

private:
	enum {
		EVENT_SCREENSHAKE = idTarget::EVENT_MAXEVENTS
	};

	void Event_Activate( idEntity *activator );
	void StartShake( float intensity, int duration ) const;
};
