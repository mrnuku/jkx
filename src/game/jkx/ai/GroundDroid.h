#pragma once

#include "NPC.h"

class jkxGroundDroid : public jkxNPC {
public:
	CLASS_PROTOTYPE( jkxGroundDroid );
	void Think( ) override;
	void SetRemoteCommand( float yaw, float forward, bool run );
	void ClearRemoteCommand( );
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &direction, const char *damageDefName,
				 float damageScale, int location ) override;

protected:
	void ActivatePainBehavior( idEntity *attacker ) override;
	bool CheckActions( ) override;
	void ThinkNPC( ) override;
	bool DirectionalTurnToward( const idVec3 &position ) override;
	bool UpdateRunStatus( ) override;
	void ApplyScriptMoveSpeed( idVec3 &delta ) const override;

	float GroundSpeed( bool running ) const;
	bool UsesDroidBehavior( ) const;
};
