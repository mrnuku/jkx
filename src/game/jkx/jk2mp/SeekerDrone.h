#pragma once

class jkxSeekerDrone : public idEntity {
public:
	CLASS_PROTOTYPE( jkxSeekerDrone );
	void Spawn( );
	static bool Deploy( idPlayer &player );
	void Think( ) override;
	void ClientPredictionThink( ) override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;

private:
	void UpdateOrbit( );
	idPlayer *FindGenericEnemyIndex( idPlayer &player );
	idEntityPtr<idPlayer> owner;
	idEntityPtr<idPlayer> enemy;
	int					  droneExistTime = 0;
	int					  droneFireTime	 = 0;
};
