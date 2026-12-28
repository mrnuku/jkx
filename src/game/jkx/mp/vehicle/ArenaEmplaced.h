// Copyright (C) 2026 JKX
#pragma once

#include "EmplacedPolicy.h"

class jkxMultiplayerPlayer;
class jkxNPC;

class jkxArenaEmplaced : public idAnimatedEntity {
public:
	CLASS_PROTOTYPE( jkxArenaEmplaced );

	void Spawn( );
	~jkxArenaEmplaced( ) override;
	void Think( ) override;
	void FreeModelDef( ) override;
	void ClientPredictionThink( ) override;
	bool ClientStale( ) override;
	void ResolveUser( );
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;
	bool ClientReceiveEvent( int event, int time, const idBitMsg &msg ) override;
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 float damageScale, int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;
	const idPlayer *OperatorJK3MP( ) const;
	bool OccupiedBy( const jkxMultiplayerPlayer &player ) const;
	bool TryHeal( idPlayer &actor );

	int DisplayMaximum( ) const {
		return jkx::EmplacedHealthMP( canRespawn );
	}
	void Release( );
	void Command( jkxMultiplayerPlayer &player, usercmd_t &cmd );
	bool CommandNPC( jkxNPC &actor, const idAngles &view, bool attack );

	idAngles CurrentAim( ) const {
		return aim;
	}
	idAngles Aim( const idAngles &view ) const;

private:
	enum {
		EVENT_RECOIL = idAnimatedEntity::EVENT_MAXEVENTS
	};

	void StartRecoil( int time );
	void AimBarrel( );
	void MuzzleFlash( int index, idVec3 origin, idVec3 direction );
	void Event_Use( idEntity *activator );
	void UpdateUser( );
	void UpdateDamage( );
	void UpdateAppearance( );
	void ClearWarningMP( );
	void PresentWarningMP( );
	void Fire( idActor &actor, const idAngles &view );
	idEntityPtr<jkxNPC>				  npc;
	idEntityPtr<jkxMultiplayerPlayer> occupant;
	int								  ownerLife	   = 0;
	int								  ownerSpawnId = 0;
	int								  nextThink	   = 0;
	int								  nextShot	   = 0;
	int								  warningUntil = 0;
	int								  warningModel = -1;
	int								  smokeUntil   = 0;
	int								  nextSmoke	   = 0;
	int								  respawnTime  = 0;
	bool							  canRespawn   = false;
	bool							  useHeld	   = false;
	bool							  rightBarrel  = false;
	float							  constraint   = 60.0f;
	idAngles						  baseAngles   = ang_zero;
	idAngles						  aim		   = ang_zero;
	jointHandle_t					  barrel	   = INVALID_JOINT;
};
