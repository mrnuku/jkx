// Copyright (C) 2026 JKX
#pragma once

class jkxPeriodicMover : public idMover_Periodic {
public:
	float RadarRadiusJK3MP( ) const;
	idVec3 RadarOriginJK3MP( int time ) const;
	CLASS_PROTOTYPE( jkxPeriodicMover );
	void Spawn( );

	int AsteroidMaximumJK3MP( ) const {
		return asteroidMaximum;
	}

	void SendAsteroidHealthJK3MP( int clientNum ) const;
	bool ClientReceiveEvent( int event, int time, const idBitMsg &msg ) override;
	bool ClientStale( ) override;
	void LaunchAsteroid( const idVec3 &start, const idVec3 &end, int duration, const idAngles &angles,
						 const idAngles &spin );
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 float damageScale, int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	bool ImpactInsteadOfPush( ) const;
	bool CrushBlocker( idEntity *obstacle );

private:
	enum {
		EVENT_ASTEROID_HEALTH = idMover_Periodic::EVENT_MAXEVENTS
	};

	int	 asteroidMaximum	= 0;
	int	 asteroidHealthTime = -1;
	bool breakableRotor	  = false;
	int painDebounceTime = 0;
	bool asteroid		  = false;
	void Rotate( bool moving );
	void Bob( bool moving, bool initial );
	void Pendulum( );
	void Event_Activate( idEntity *activator );
	void Event_Touch( idEntity *other, trace_t *trace );
	void Event_Break( idEntity *attacker );
	void Event_TeamBlocked( idEntity *part, idEntity *obstacle );
	void Event_PartBlocked( idEntity *obstacle );
};
