// Copyright (C) 2026 JKX
#pragma once

class jkxPortableSentry : public idAnimatedEntity {
public:
	CLASS_PROTOTYPE( jkxPortableSentry );

	~jkxPortableSentry( ) override;
	static bool CheckPlacement( idPlayer &player, idVec3 &origin );
	static jkxPortableSentry *PlaceMP( idPlayer &player, const idVec3 &origin );

	enum {
		EVENT_DEPLOYMENT_SIDE = idAnimatedEntity::EVENT_MAXEVENTS
	};

	int DeploymentSideMP( ) const {
		return deploymentSide;
	}

	bool ClientReceiveEvent( int event, int time, const idBitMsg &msg ) override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;
	bool ClientStale( ) override;
	void ClientPredictionThink( ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	static bool Place( idPlayer &player );
	void Spawn( );
	void Think( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void KnockDown( );

	idEntity *CurrentEnemy( ) const {
		return enemy.GetEntity( );
	}

	int AttackDebounceTime( ) const {
		return attackDebounce;
	}

	int Ammo( ) const {
		return count;
	}

	idActor *Owner( ) const {
		return owner.GetEntity( );
	}

private:
	void Event_Activate( idEntity *activator );
	void ApplyAim( );
	void TurnToward( float turn, float tilt );
	void CheckSupportMP( );
	void ThinkMP( );
	void TurretClientRunMP( );
	float idealYaw	 = 0.0f;
	float idealPitch = 0.0f;
	int	  idleTime	 = 0;
	int	  aimFrame	 = -1;
	int	  lastAimTime = -1;
	void RemoveMP( bool destroyed, idEntity *attacker );
	idPhysics_RigidBody body;
	int					ownerTeam	 = 0;
	int					deploymentSide = 0;
	int					expireTime	 = 0;
	bool				shuttingDown = false;
	bool				received	 = false;
	bool				removing	 = false;
	bool ReadMuzzle( idVec3 &origin, idVec3 &direction );
	void Track( );
	idActor *FindEnemy( const idVec3 &muzzle );
	bool Visible( const idActor &actor, const idVec3 &muzzle, bool acquiring ) const;
	void Fire( const idVec3 &position, const idVec3 &direction );
	idEntityPtr<idActor> enemy;
	int					 nextTrack		 = 0;
	int					 attackDebounce	 = 0;
	int					 lostTargetUntil = 0;
	int					 pingUntil		 = 0;
	int					 nextPing		 = 0;
	float				 yaw			 = 0.0f;
	float				 pitch			 = 0.0f;
	idEntityPtr<idActor> owner;
	int					 count	  = 0;
	int					 deployAt = 0;
	int					 toppleAt = -1;
	idVec3				 uprightOrigin;
	idAngles			 uprightAngles;
};
