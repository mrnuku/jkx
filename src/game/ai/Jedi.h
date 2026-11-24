#include "../JK2CombatPolicy.h"
#include "../weapon/SaberPresentation.h"
#include "../weapon/SaberMoveController.h"
#pragma once

class jkxJedi : public idAI {
public:
	CLASS_PROTOTYPE( jkxJedi );
	CLASS_STATES_PROTOTYPE( jkxJedi );

	~jkxJedi( ) override;
	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Think( ) override;
	bool TrySaberMeleeParry( idActor &attacker, const idVec3 &start, const idVec3 &contact ) override;
	bool TrySaberBoltParry( idEntity *attacker, const trace_t &contact, const idVec3 &incoming,
							idVec3 &outgoing ) override;

public:
	jkxSaberMoveController &HeldMoves( ) {
		return saberMoves;
	}

	bool CanGuardHeldBlade( ) const;
	bool PlayBladeReaction( jkx::saberMoveName_t move, bool broken );

protected:
	void OnDeath( ) override;
	void Event_PostSpawn( ) override;
	bool MoveToEnemy( ) override;

private:
	enum phase_t {
		READY,
		WINDUP,
		STRIKE,
		RECOVER,
		BUTTERFLY,
		JUMP_CHASE,
		FORCE_CAST,
		SABER_FLIGHT,
		GUARD,
		TRANSITION,
		FLIP_ATTACK,
		ATTACK_BOUNCE
	};

	jkxSaberMoveController saberMoves;

	enum forcePower_t {
		FORCE_PUSH,
		FORCE_PULL,
		FORCE_SPEED,
		FORCE_GRIP,
		FORCE_LIGHTNING,
		FORCE_SABER_THROW,
		FORCE_POWER_COUNT
	};

	struct forceMove_t {
		const char *rankKey;
		const char *cue;
		const char *clip;
		float		minRange;
		float		maxRange;
		int			cost;
	};

	static const forceMove_t forceMoves[ FORCE_POWER_COUNT ];
	bool StartPhase( phase_t phase, const char *clip, bool loop = false, bool mobile = false,
					 jkx::saberMoveName_t			 move  = jkx::LS_NONE,
					 jkxSaberMoveController::event_t event = jkxSaberMoveController::ADVANCE );
	void TryForcePower( );
	bool StartForcePower( forcePower_t power, idActor &target, int rank );
	void UpdateForcePower( );
	void EndForceChannel( bool playRelease );
	bool ForceTrace( const idActor &target, float range ) const;
	void UpdateThrownSaber( );
	void ClearThrownSaber( );
	void PresentBlade( const idVec3 &base, const trace_t &solid );
	bool StartMove( jkx::saberMoveName_t			move,
					jkxSaberMoveController::event_t event = jkxSaberMoveController::ADVANCE );
	float EnemyDistance( const idEntity &target ) const;
	bool CanStrike( idEntity &target ) const;
	bool HasQuickReactions( ) const;
	stateResult_t State_Legs_SaberSpin( const stateParms_t &parms );
	stateResult_t State_Torso_SaberMove( const stateParms_t &parms );
	void AdjustAggression( int change );
	void RateEnemy( const idEntity *target );
	jk2::jediRank_t Rank( ) const;
	bool TryFootwork( idEntity &target );
	void TryAttack( );
	phase_t CombatPhase( ) const;
	void ReadIncomingSwing( );
	bool TryJumpChase( );
	void CombatDecisions( idEntity &opponent );
	void UpdatePhase( );
	void UpdateBlade( );
	bool ReadBlade( idVec3 &base, trace_t &trace );


	jkxSaberPresentation		  presentation;
	idEntityPtr<idAnimatedEntity> hilt;
	idEntityPtr<idEntity>		  rangedThreat;
	idEntityPtr<idEntity>		  observedAttacker;
	idVec3						  observedBase	   = vec3_origin;
	idVec3						  observedTip	   = vec3_origin;
	qhandle_t					  forceArcHandle   = -1;
	qhandle_t					  thrownHiltHandle = -1;
	phase_t						  tactic		   = READY;
	int							  attackStyle	   = 5;
	int							  phaseStart	   = 0;
	int							  phaseEnd		   = 0;
	int							  nextAttack	   = 0;
	bool						  counter		   = false;
};
