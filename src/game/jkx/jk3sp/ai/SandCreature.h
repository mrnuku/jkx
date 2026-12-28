// Copyright (C) 2026 JKX
#pragma once

#include "../../ai/NPC.h"

class jkxSandCreature : public jkxNPC {
public:
	CLASS_PROTOTYPE( jkxSandCreature );
	CLASS_STATES_PROTOTYPE( jkxSandCreature );
	void Present( ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;

protected:
	bool CheckActions( ) override;

private:
	bool Autonomous( ) const;
	void ApplyScriptMoveSpeed( idVec3 &delta ) const override;
	int Pose( const char *name );
	void Shake( float scale, int duration );
	void PushEnts( );
	void Strike( idActor &target, bool miss );
	void CheckMovingEnts( );
	void Seek( const idVec3 &pos );
	void Chase( idEntity &target );
	void MoveEffect( );
	bool LeavesTurf( const idVec3 &direction, float speed ) const;
	void Travel( bool walk );
	void Surface( );
	stateResult_t State_SandCreature( const stateParms_t &parms );
};
