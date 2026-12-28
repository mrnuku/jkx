// Copyright (C) 2026 JKX
#pragma once

#include "NPC.h"

class jkxMark : public jkxNPC {
public:
	CLASS_PROTOTYPE( jkxMark );
	CLASS_STATES_PROTOTYPE( jkxMark );
	void Spawn( );
	void Think( ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;

protected:
	void OnDeath( ) override;
	bool CheckActions( ) override;

private:
	bool Second( ) const;
	bool ExplodePart( const char *surface, const char *socket );
	bool HitPart( const char *surface, int damage );
	void Dying( );
	void Hunt( );
	void AttackFirst( bool clear, int distance );
	void AttackSecond( bool clear, int distance );
	stateResult_t State_Mark( const stateParms_t &parms );
};
