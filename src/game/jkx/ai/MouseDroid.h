// Copyright (C) 2026 JKX
#pragma once

#include "GroundDroid.h"

class jkxMouseDroid : public jkxGroundDroid {
public:
	CLASS_PROTOTYPE( jkxMouseDroid );
	CLASS_STATES_PROTOTYPE( jkxMouseDroid );
	void Spawn( );
	void Think( ) override;

	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 float damageScale, int location ) override;

protected:
	void ThinkNPC( ) override;
	stateResult_t State_StaticPose( const stateParms_t &parms );
	void OnDeath( ) override;

private:
	jk2::painSource_t painSource = jk2::painSource_t::ORDINARY;
	void Event_Touch( idEntity *other, trace_t *trace );
};
