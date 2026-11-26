#pragma once

#include "NPC.h"

class jkxStormtrooper : public jkxNPC {
public:
	CLASS_PROTOTYPE( jkxStormtrooper );
	CLASS_STATES_PROTOTYPE( jkxStormtrooper );

protected:
	bool CheckForEnemy( bool useFov, bool force = false ) override;
	bool CheckActions( ) override;
	bool UpdateRunStatus( ) override;
	bool CheckAction_RangedAttack( rvAIAction *action, int animNum ) override;

private:
	stateResult_t State_Trooper( const stateParms_t &parms );
	void UpdateInvestigation( );
	bool CheckEnemyStealth( idActor &target );
	bool NoticeEnemy( idActor &target, int delay );
	void InvestigateEvent( const idVec3 &position, int level );
};
