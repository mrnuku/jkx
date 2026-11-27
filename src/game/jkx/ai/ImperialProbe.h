#pragma once

#include "NPC.h"

class jkxImperialProbe : public jkxNPC {
public:
	CLASS_PROTOTYPE( jkxImperialProbe );

	void Spawn( );
	void ThinkNPC( ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction, int location ) override;

protected:
	bool CheckActions( ) override;
	void OnEnemyChange( idEntity *oldEnemy ) override;
	void OnDeath( ) override;

private:
	bool UsesProbeBehavior( ) const;
	void Chatter( bool engaged );
	void Hunt( idActor &target, bool visible, idVec3 &velocity, int skill );
	void SetFlightClip( const char *clip );
	bool FireBolt( idActor &target, int skill );
};
