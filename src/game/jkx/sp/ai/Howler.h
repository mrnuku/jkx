// Copyright (C) 2026 JKX
#pragma once

#include "../../ai/NPC.h"

class jkxHowler : public jkxNPC {
public:
	CLASS_PROTOTYPE( jkxHowler );
	CLASS_STATES_PROTOTYPE( jkxHowler );
	void Think( ) override;
	void PlayPainSound( int damage ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;

private:
	bool sonicInitialized = false;
	stateResult_t State_Howler( const stateParms_t &parms );
	void ApplyScriptMoveSpeed( idVec3 &delta ) const override;
	void AttackJK2( );
	void CombatJK2( );
	stateResult_t CombatJK3( int now );
	void Patrol( bool academy );
	void PursueJK3( const idVec3 &offset, float distance, bool visible );
	void SelectGaitJK3( float distanceSquared );
	void RetreatJK3( const idVec3 &offset );
	void Attack( float distance, bool howl = false );
	void TryDamage( bool tongue, int damage );
	bool TryJump( const idVec3 &offset, bool retry = false );
	bool EnemyDown( ) const;
	void Howl( );
	bool SonicPulse( );
	void SpeakHowler( );
	void StopHowl( );
	void Gait( const char *name );
};
