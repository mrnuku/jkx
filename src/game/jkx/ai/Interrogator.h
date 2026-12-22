#pragma once

#include "NPC.h"

class jkxInterrogator : public jkxNPC {
public:
	CLASS_PROTOTYPE( jkxInterrogator );

	void Spawn( );
	void ThinkNPC( ) override;

protected:
	bool CheckActions( ) override;
	void OnEnemyChange( idEntity *oldEnemy ) override;
	void OnDeath( ) override;

private:
	void PartsMove( );
	void Hunt( const idVec3 &origin, idEntity &target, const idVec3 &targetOrigin, bool inRange );
};
