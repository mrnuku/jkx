
#ifndef __GAME_WORLDSPAWN_H__
#define __GAME_WORLDSPAWN_H__
#include "jkx/entity/AmbientSet.h"
#include "jkx/entity/Outside.h"
#include "jkx/mp/Throw.h"

class jkxWeather;

/*
===============================================================================

  World entity.

===============================================================================
*/

class idWorldspawn : public idEntity {
	friend class jkxAmbientSet;

public:
	CLASS_PROTOTYPE( idWorldspawn );
	jkxAmbientSet ambientSet;
	jkxOutside	outside;
	jkxWeather *weather			   = NULL;
	bool		weatherInitialized = false;

	~idWorldspawn( );

	void Spawn( void );
	bool OnLadder( const idVec3 &feet ) const;

	enum {
		EVENT_SHADER_REMAP = idEntity::EVENT_MAXEVENTS,
		EVENT_AMBIENT_SET,
		EVENT_TELEPORT_PULSE,
		EVENT_BRUSH_CHUNKS,
		EVENT_MISSILE_SPEED,
		EVENT_SCRIPT_SOUND,
		EVENT_MISSILE_GRAVITY_SPEED
	};

	void SetMissileSpeedMP( const idEntity &missile, float speed );
	void SendMissileSpeedsMP( const idMessageSender &sender, int clientNum ) const;
	void ReceiveMissileSpeedMP( const idBitMsg &msg, bool shrapnelGravity );
	jkx::missileSpeedMP_t MissileSpeedMP( int spawnId, int launchTime ) const;

	void SetScriptTimeScale( float scale );
	void SetAmbientSet( const char *name );
	void SendAmbientSet( const idMessageSender &sender ) const;
	void ReceiveAmbientSet( const idBitMsg &msg );
	void ReceiveScriptSoundJK3MP( const idBitMsg &msg );

	bool ClientReceiveEvent( int event, int time, const idBitMsg &msg ) override;

	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	float previousTimeScale = 1.0f;
	float scriptTimeScale	= 0.0f;
	void ReadLadders( );
	idList<int>					  ladderEnds;
	idList<idPlane>				  ladderPlanes;
	idList<jkx::missileSpeedMP_t> missileSpeeds;
	void StartStorms( );
	void Event_RainThink( int source, int count );
	void Event_StartScore( );
	void Event_Remove( void );
};

#endif /* !__GAME_WORLDSPAWN_H__ */
