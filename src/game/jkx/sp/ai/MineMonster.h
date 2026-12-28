// Copyright (C) 2026 JKX
#pragma once

#include "../../ai/NPC.h"

class jkxMineMonster : public jkxNPC {
public:
	CLASS_PROTOTYPE( jkxMineMonster );
	CLASS_STATES_PROTOTYPE( jkxMineMonster );
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;

protected:
	bool CheckActions( ) override;
	bool UpdateRunStatus( ) override;

private:
	bool MineBehavior( ) const;
	void Patrol( );
	void Combat( );
	void Attack( float height );
	void TryDamage( int damage );
	stateResult_t State_MineMonster( const stateParms_t &parms );
};
