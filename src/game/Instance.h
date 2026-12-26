//----------------------------------------------------------------
// Instance.h
//
// Copyright 2002-2005 Raven Software
//----------------------------------------------------------------

#ifndef __INSTANCE_H__
#define __INSTANCE_H__

#include "Game_local.h"
#include "jkx/mp/ShaderRemap.h"

class rvInstance {
public:
	rvInstance( int id, bool deferPopulate = false );
	~rvInstance();

	void Populate( int serverChecksum = 0 );
	void PopulateFromMessage( int spawnCount, int populateIndex, int checksum );
	void Restart( void );
	
	void JoinInstance( idPlayer* player );
	void SendShaderState( int clientNum ) const;
	void AddShaderRemap( int sourceIndex, int time, const idEntity *source );
	int GetInstanceID( void );

	void SetSpawnInstanceID( int newInstance );

	int GetSpawnInstanceID( ) const {
		return spawnInstanceID;
	}

	void PrintMapNumbers( void );
	int	GetNumMapEntities( void ) { return numMapEntities; }
	unsigned short GetMapEntityNumber( int i ) { return mapEntityNumbers[ i ]; }

private:
	jkx::shaderState_t shaderState;
	void ResetShaderState( );
	void ApplyShaderState( int first ) const;
	void					BuildInstanceMessage( void );

	int						instanceID;
	int						spawnInstanceID;
	unsigned short*			mapEntityNumbers;
	int						numMapEntities;
	int						initialSpawnCount;
	
	idBitMsg				mapEntityMsg;
	byte					mapEntityMsgBuf[ MAX_GAME_MESSAGE_SIZE ];
};

ID_INLINE int rvInstance::GetInstanceID( void ) {
	return instanceID;
}

#endif
