// Copyright (C) 2026 JKX
#pragma once

#include "NPC.h"

class jkxInterrogator : public jkxNPC {
public:
	CLASS_PROTOTYPE( jkxInterrogator );

	void Spawn( );
	void BehaviorJK3MP( );
	void DeathJK3MP( );
	void ApplyToolsJK3MP( );
	void ThinkNPC( ) override;
	void AdjustFlySpeed( idVec3 &velocity ) override;

protected:
	bool CheckActions( ) override;
	void OnEnemyChange( idEntity *oldEnemy ) override;
	void OnDeath( ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void DeathEffect( );

private:
	void Decide( );
	void PartsMove( );
	void ApplyTools( );
	void Hunt( const idVec3 &origin, idEntity &target, const idVec3 &targetOrigin, bool inRange, bool visible );
};
