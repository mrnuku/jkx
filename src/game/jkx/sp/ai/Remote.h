// Copyright (C) 2026 JKX
#pragma once

#include "../../ai/NPC.h"

class jkxRemote : public jkxNPC {
public:
	CLASS_PROTOTYPE( jkxRemote );

	void Spawn( );
	void ThinkNPC( ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction, int location ) override;

protected:
	bool CheckActions( ) override;
	void OnDeath( ) override;
	void AdjustFlySpeed( idVec3 &velocity ) override;

private:
	void Strafe( idVec3 &velocity );
	void MaintainHeight( idVec3 &velocity );
	void AttackRemote( idActor &target, idVec3 &velocity );
	void Hunt( idActor &target, bool visible, float idealSquared, idVec3 &velocity );
	void Fire( idActor &target );
};
