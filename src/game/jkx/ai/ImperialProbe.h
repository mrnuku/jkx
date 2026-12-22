#pragma once

#include "NPC.h"

namespace jkx {
bool DroidFlightOrderSP( const idDict &args );
float StrafeDroidSP( idActor &actor, const idVec3 &left, idVec3 &velocity, const char *deadline, float lateral = 256.0f,
					 float lift = 32.0f );
}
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
	bool FireBlaster( idActor &target, int skill );
};
