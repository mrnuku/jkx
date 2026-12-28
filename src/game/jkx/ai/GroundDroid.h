// Copyright (C) 2026 JKX
#pragma once

#include "NPC.h"

class jkxGroundDroid : public jkxNPC {
public:
	CLASS_PROTOTYPE( jkxGroundDroid );
	void Spawn( );
	void Think( ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void SetRemoteCommand( float yaw, float forward, bool run );
	void ClearRemoteCommand( );
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &direction, const char *damageDefName,
				 float damageScale, int location ) override;

protected:
	void ActivatePainBehavior( idEntity *attacker ) override;
	bool CheckActions( ) override;
	void ThinkNPC( ) override;
	void OnDeath( ) override;
	bool DirectionalTurnToward( const idVec3 &position ) override;
	bool UpdateRunStatus( ) override;
	void ApplyScriptMoveSpeed( idVec3 &delta ) const override;

	float GroundSpeed( bool running ) const;
	bool UsesDroidBehavior( ) const;
	void UpdateMotor( bool moving );

private:
	bool Astromech( ) const;
	void SpinDroid( );
	void UpdateDroidPose( bool spinning );
	void DroidChatter( );
};
