// Copyright (C) 2026 JKX
#pragma once

#include "TurretMPPolicy.h"

class jkxArenaTurretHead;

class jkxArenaTurret : public idAnimatedEntity {
public:
	CLASS_PROTOTYPE( jkxArenaTurret );
	void Spawn( );

	int DisplayMaximum( ) const {
		return spawnArgs.GetInt( "showhealth" ) ? initialHealth : 0;
	}

	int DisplayTeam( ) const {
		const int side = spawnArgs.GetInt( "teamowner" );
		return !side && kind == jkx::TURRET_HOTH ? spawnArgs.GetInt( "alliedteam" ) : side;
	}
	bool TryHeal( idPlayer &actor );
	void Think( ) override;
	void ClientPredictionThink( ) override;
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;
	void ReplayRespawnJK3MP( int clientNum ) const;
	bool ClientReceiveEvent( int event, int time, const idBitMsg &msg ) override;
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 float damageScale, int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;

private:
	enum {
		EVENT_TURRET_RESPAWN = idAnimatedEntity::EVENT_MAXEVENTS
	};
	void Event_Toggle( idEntity *activator );
	jkxArenaTurretHead *Head( ) const;
	void ApplyPose( );
	void SetBroken( bool broken );
	void SetMoving( bool moving );
	void Animate( int anim, int startTime );
	bool Muzzle( idVec3 &position, idVec3 &direction );
	void Aim( );
	void Fire( );
	void TurnOff( );
	bool CanSee( idEntity &other, bool acquiring ) const;
	bool FindEnemies( );
	void BaseThink( );

	jkx::turretTypeMP_t	  kind = jkx::TURRET_G2;
	idEntityPtr<idEntity> enemy;
	idAngles			  baseAngles		 = ang_zero;
	idAngles			  aim				 = ang_zero;
	float				  scale				 = 1.0f;
	float				  yawRate			 = 0;
	float				  pitchRate			 = 0;
	float				  spread			 = 0;
	float				  turnSpeed			 = 20;
	float				  radius			 = 0;
	int					  phase				 = 0;
	int					  shotSpeed			 = 0;
	int					  shotDamage		 = 0;
	int					  initialHealth		 = 0;
	int					  wait				 = 0;
	int					  nextThink			 = 0;
	int					  lastMoveTime		 = 0;
	int					  lostTargetUntil	 = 0;
	int					  attackDebounceTime = 0;
	int					  painDebounceTime	 = 0;
	int					  painTargetTime	 = 0;
	int					  setTime			 = 0;
	int					  respawnTime		 = 0;
	int					  pingUntil			 = 0;
	int					  animState			 = -1;
	int					  animTime			 = 0;
	int					  flags				 = 0;
	bool				  floorMounted		 = false;
	bool				  enabled			 = false;
	bool				  tracking			 = false;
	bool				  alternate			 = false;
	jointHandle_t		  pitchJoint		 = INVALID_JOINT;
	jointHandle_t		  muzzleJoint[ 2 ]	 = { INVALID_JOINT, INVALID_JOINT };
	idVec3				  muzzleOffset[ 2 ];
	idVec3				  muzzleDirection[ 2 ];
};
