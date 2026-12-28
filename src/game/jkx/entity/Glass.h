// Copyright (C) 2026 JKX
#pragma once

class jkxGlass : public idEntity {
public:
	CLASS_PROTOTYPE( jkxGlass );
	~jkxGlass( ) override;
	void Spawn( );
	void Think( ) override;
	void ClientPredictionThink( ) override;
	void ThinkMatchPaused( int deltaMsec ) override;
	bool ClientStale( ) override;
	bool ClientReceiveEvent( int event, int time, const idBitMsg &msg ) override;
	void DamageAtContact( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
						  float scale, int location, const idVec3 &point );
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;

private:
	void Event_Use( idEntity *activator );
	void Fracture( idEntity *attacker, const idVec3 &point, const idVec3 &direction, float radius );
	void ClearPane( );

	enum {
		EVENT_GLASS = idEntity::EVENT_MAXEVENTS
	};

	void SendShards( const idVec3 &point, const idVec3 &direction, float radius );
	void StartShards( const idVec3 &point, const idVec3 &direction, float radius );
	void UpdateShards( );
	void ClearShards( );
	struct fracture_t;
	fracture_t	 *fracture	 = NULL;
	const idVec3 *contact	 = NULL;
	bool		  shardEvent = false;
};
