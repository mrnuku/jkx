// Copyright (C) 2026 JKX
#pragma once

class jkxMultiplayerPlayer;

class jkxSiegeItem : public idEntity {
public:
	CLASS_PROTOTYPE( jkxSiegeItem );
	~jkxSiegeItem( ) override;
	void Spawn( );
	void Think( ) override;
	void ThinkMatchPaused( int deltaMsec ) override;
	void ClientPredictionThink( ) override;
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;
	void Release( bool death );
	bool Deliver( jkxMultiplayerPlayer &player, const char *goal );
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 float damageScale, int location ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;

	bool CarriedBy( const idPlayer &player ) const {
		return carrier.GetEntity( ) == &player;
	}

	bool OnRadar( ) const {
		return radar && !IsHidden( );
	}

	bool Pulsing( ) const {
		return flashing || painUntil > gameLocal.time;
	}

private:
	idEntityPtr<idPlayer> carrier;
	idVec3				  home;
	idVec3				  velocity;
	idVec3				  smoothed		= vec3_origin;
	int					  smoothTime	= -1;
	float				  gravityStep	= 0;
	int					  snapshotOwner = 0;
	int					  returnAt		= 0;
	int					  nextStep		= 0;
	int					  chargeAt		= 0;
	int					  painUntil		= 0;
	bool				  radar			= false;
	bool				  flashing		= false;
	bool				  pickedUp		= false;
	bool				  finished		= false;
	bool				  releasing		= false;
	void Event_Use( idEntity *activator );
	void Event_Touch( idEntity *other, trace_t *trace );
	void SetContents( );
	void RemoveOwner( );
	void ReturnHome( );
	void Finish( const char *key );
	void MoveItem( );
	void PresentItem( );
	bool DropClear( const idVec3 &pos );
	void Fire( const char *key );
};
