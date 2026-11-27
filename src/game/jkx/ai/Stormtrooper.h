#pragma once

#include "NPC.h"
#include "Squad.h"

class jkxStormtrooper : public jkxNPC {
public:
	CLASS_PROTOTYPE( jkxStormtrooper );
	CLASS_STATES_PROTOTYPE( jkxStormtrooper );

protected:
	bool UsesDefaultSleep( ) const override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction, int location ) override;
	bool CheckForEnemy( bool useFov, bool force = false ) override;
	bool CheckActions( ) override;
	bool UpdateRunStatus( ) override;
	void UpdateWeaponPresentation( ) override;
	bool GetWatchPoint( idVec3 &point ) override;
	idEntity *FindCombatPoint( const idEntity &target, int &cost ) override;
	bool EvaluateCombatPoint( idEntity &point, const idEntity &target, int &cost ) override;
	bool CheckAction_RangedAttack( rvAIAction *action, int animNum ) override;

private:
	stateResult_t State_Trooper( const stateParms_t &parms );
	stateResult_t State_PatrolTorso( const stateParms_t &parms );
	stateResult_t State_PatrolLegs( const stateParms_t &parms );
	bool OfficerPatrolPose( ) const;
	stateResult_t State_Torso_Surrender( const stateParms_t &parms );
	bool CheckSurrender( );
	bool Surrender( );
	void UpdateInvestigation( );
	void UpdatePatrolLook( );
	bool CanLookAround( ) const;
	bool RouteToFreePoint( idEntity &point, idVec3 &destination, int &area, int &cost );
	bool MoveToRetreatPoint( );
	void CommandSquad( jk2::squad_t &group );
	void StartLostEnemySearch( const idVec3 &enemyPosition, bool traceGroup );
	void UpdateLostEnemySearch( );
	void AssignManeuver( jk2::squad_t &group );
	bool TransferMoveGoal( jk2::squad_t &group );
	bool CheckPlayerTeamStealth( );
	bool CheckEnemyStealth( idActor &target );
	bool NoticeEnemy( idActor &target, int delay );
	bool RequestCoverFire( const jk2::squad_t &group, const idVec3 &muzzle, const char *attackName, idVec3 impact );
	bool InvestigationDestination( const idVec3 &position, idVec3 &goal );
	void InvestigateEvent( const idVec3 &position, int level );
};
