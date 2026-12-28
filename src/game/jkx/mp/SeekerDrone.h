// Copyright (C) 2026 JKX
#pragma once

class jkxSeekerDrone : public idEntity {
public:
	CLASS_PROTOTYPE( jkxSeekerDrone );
	void Spawn( );
	static bool Deploy( idPlayer &player, int &until );
	void Think( ) override;
	void ClientPredictionThink( ) override;
	bool ClientReceiveEvent( int event, int time, const idBitMsg &msg ) override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;

private:
	enum {
		EVENT_DRONE_FIRE = idEntity::EVENT_MAXEVENTS
	};

	void FireSound( const idVec3 &origin ) const;
	void UpdateOrbit( );
	idPlayer *FindGenericEnemyIndex( idPlayer &player );
	idEntityPtr<idPlayer> owner;
	idEntityPtr<idPlayer> enemy;
	int					  droneExistTime = 0;
	int					  droneFireTime	 = 0;
};
