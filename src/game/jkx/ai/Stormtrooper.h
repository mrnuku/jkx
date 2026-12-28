// Copyright (C) 2026 JKX
#pragma once

#include "NPC.h"
#include "Squad.h"

namespace jkx {
struct alertEvent_t;
void AdjustAimSP( idDict &args, int change );

inline void TrooperPainPosture( idDict &args, int now ) {
	args.SetBool( "underFire", true );
	args.Delete( "duck" );
	args.Delete( "hideTime" );
	args.SetInt( "stand", now + 2000 );
}
}

class jkxStormtrooper : public jkxNPC {
public:
	void BeginAmbush( );
	bool CheckCombatDanger( );
	CLASS_PROTOTYPE( jkxStormtrooper );
	CLASS_STATES_PROTOTYPE( jkxStormtrooper );

public:
	void Think( ) override;
	bool ForceThrowReceiver( ) const;
	void ReceiveForceThrow( idActor &caster, bool pull, int rank );
	bool SelectBobaAlternateJK3( );
	bool BobaStopKnockdown( const idVec3 &direction, bool force );
	bool BobaFaceEnemy( idActor &target, jkx::weapon_t weapon, bool alternate, idVec3 &direction );
	void RocketeersAvoidDangerousFalls( );
	bool FlyStartJK3( int duration );
	void DempDecloakJK3( );
	void SaboteurCloak( bool active, int uncloakTime = 2000 );


protected:
	void OnDeath( ) override;
	bool UsesDefaultSleep( ) const override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction, int location ) override;
	bool CheckForEnemy( bool useFov, bool force = false ) override;
	bool CheckActions( ) override;
	bool UpdateRunStatus( ) override;
	void UpdateWeaponPresentation( ) override;
	bool GetWatchPoint( idVec3 &point ) override;
	bool CheckAction_RangedAttack( rvAIAction *action, int animNum ) override;

private:
	bool jetLoopsInitialized = false;
	stateResult_t State_Trooper( const stateParms_t &parms );
	stateResult_t State_PatrolTorso( const stateParms_t &parms );
	stateResult_t State_PatrolLegs( const stateParms_t &parms );
	bool OfficerPatrolPose( ) const;
	bool TuskenAttackJK3( );
	bool RangedAttackJK3( );
	// Set only across UpdateAction's synchronous CheckAction callback.
	bool specialistShot = false;
	bool ResolveBlockedShotJK3( bool sniper );
	bool SpecialistGoalSP( bool sniper, bool visible, float distanceSquared, bool stalled );
	bool BobaReceiver( ) const;
	void ReceiveBobaThrow( idActor &caster, bool pull, int rank );
	bool TrooperThinkJK3( );
	bool ScanTroopTargetJK3( );
	bool TuskenTauntJK3( );
	bool CanMove( ) const override;
	void TroopFlank( idVec3 &order, bool eligible );
	bool StartReaction( const char *clip, bool stop = true );
	void UpdateReaction( );
	stateResult_t State_Reaction( const stateParms_t &parms );
	void ThinkNPC( ) override;
	void AdjustFlySpeed( idVec3 &velocity ) override;
	void RocketMaintainHeightJK3( idVec3 &velocity, const idVec3 &delta );
	bool RocketTrooperJK3( );
	bool RocketFireJK3( idActor &target );
	void OfficerFlightJK3( );
	bool CheckJetJump( bool rocket, const idVec3 *blockedGoal = NULL );
	bool BobaUpdate( );
	void AdjustHealthByDamage( int damage ) override;
	void Event_BobaRespawn( );
	stateResult_t State_BobaFlame( const stateParms_t &parms );
	bool BobaPoint( bool sniper, bool respawn );
	void BobaTacticsSelect( float distance, int count );
	void BobaFireFlameThrower( );
	void BobaStopFlameThrower( );
	void BobaChangeWeapon( const char *attack );
	void BobaPain( );
	bool JetPackPoseJK3( );
	stateResult_t State_JetPack( const stateParms_t &parms );
	void FlyStopJK3( );
	bool CheckSurrender( ) override;
	void Investigate( );
	idVec3 InvestigationLook( );
	bool RespondToDanger( const jkx::alertEvent_t *event );
	void UpdatePatrolLook( );
	bool CanLookAround( ) const;
	bool InvestigationDestination( const idVec3 &position, idVec3 &goal );
	void InvestigateEvent( const idVec3 &position, int level );
};
