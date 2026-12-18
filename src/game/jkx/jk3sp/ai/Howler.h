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
	stateResult_t State_Howler( const stateParms_t &parms );
	void ApplyScriptMoveSpeed( idVec3 &delta ) const override;
	void Attack( float distance, bool howl = false );
	void TryDamage( bool tongue, int damage );
	bool TryJump( const idVec3 &offset, bool retry = false );
	bool EnemyDown( ) const;
	void Howl( );
	void SpeakHowler( );
	void StopHowl( );
	bool Bolt( const char *name, idVec3 &origin );
	void Gait( const char *name );
};
