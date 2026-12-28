// Copyright (C) 2026 JKX
#pragma once

#include "NPC.h"

class jkxImperialProbe : public jkxNPC {
public:
	CLASS_PROTOTYPE( jkxImperialProbe );

	void Spawn( );
	void ThinkNPC( ) override;
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &direction, const char *definition, float scale,
				 int location ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction, int location ) override;

protected:
	bool CheckActions( ) override;
	void AdjustFlySpeed( idVec3 &velocity ) override;
	void OnDeath( ) override;

private:
	bool dempPrimary = false;
	bool dempPulse	 = false;
	void Drift( );
	void ClearPursuit( );
	void MaintainIdleHeight( );
	void UpdateMotor( bool moving );
	bool UsesProbeBehavior( ) const;
	void Chatter( bool engaged );
	void Hunt( idActor &target, bool visible, idVec3 &velocity, int skill );
	void SetFlightClip( const char *clip );
};
