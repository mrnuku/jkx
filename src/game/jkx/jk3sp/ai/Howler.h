#pragma once

#include "../../ai/NPC.h"

class jkxHowler : public jkxNPC {
public:
	CLASS_PROTOTYPE( jkxHowler );
	CLASS_STATES_PROTOTYPE( jkxHowler );
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;

private:
	stateResult_t State_Howler( const stateParms_t &parms );
	void ApplyScriptMoveSpeed( idVec3 &delta ) const override;
	void Attack( float distance );
	void TryDamage( bool tongue, int damage );
	bool TryJump( const idVec3 &offset );
	bool EnemyDown( ) const;
	void Howl( );
	bool Bolt( const char *name, idVec3 &origin );
	void Gait( const char *name );
};
