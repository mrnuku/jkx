// Copyright (C) 2026 JKX
#pragma once

#include "../../ai/NPC.h"

class jkxBeast : public jkxNPC {
public:
	CLASS_PROTOTYPE( jkxBeast );
	CLASS_STATES_PROTOTYPE( jkxBeast );
	void Think( ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;

public:
	void DropPose( );

private:
	bool breathInitialized = false;
	void BreathEffect( );
	stateResult_t State_Beast( const stateParms_t &parms );
	void ApplyScriptMoveSpeed( idVec3 &delta ) const override;
	bool Wampa( ) const;
	bool Mutant( ) const;
	bool FastKill( const idEntity &victim ) const;
	int Play( const char *name );
	bool Playing( const char *name );
	bool Roar( );
	void Strike( const char *joint, bool grab, bool smash, bool bite, bool backhand = false );
	void Toss( idActor &target, float power, float strength, bool chance );
	bool Hold( idActor &target );
	void HandleVictim( idActor &target );
	void CheckContacts( );
	void Breath( );
	void Attack( const idVec3 &offset, bool charge, float brushRange = -1 );
	bool AttackBrush( idEntity &obstacle );
	void Pursue( const idVec3 &offset, bool visible );
	void Patrol( );
	void Combat( );
};
