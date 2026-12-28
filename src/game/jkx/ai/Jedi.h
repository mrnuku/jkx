// Copyright (C) 2026 JKX
#include "../weapon/JK2CombatPolicy.h"
#include "JediTactics.h"
#include "../gamesys/Taunt.h"
#include "../weapon/SaberPresentation.h"
#include "../weapon/SaberMoveController.h"
#pragma once

#include "NPC.h"

class jkxJedi : public jkxNPC {
public:
	CLASS_PROTOTYPE( jkxJedi );
	CLASS_STATES_PROTOTYPE( jkxJedi );

	~jkxJedi( ) override;
	bool GetWatchPoint( idVec3 &point ) override;
	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void ThinkNPC( ) override;
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &direction, const char *damageDef, float scale,
				 int location ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction, int location ) override;
	void PlayPainSound( int damage ) override;
	bool CheckPainActions( ) override;
	bool HasProtectedPainPose( );
	bool TrySaberMeleeParry( idActor &attacker, const idVec3 &start, const idVec3 &contact ) override;
	saberBoltContact_t TrySaberBoltParry( idEntity *attacker, const trace_t &contact, const idVec3 &incoming,
										  idVec3 &outgoing, bool canReflect ) override;

public:
	bool RoshTwinPresentJK3SP( ) const;
	static bool DodgeShotSP( idEntity &target, idEntity &shooter, const idVec3 &start, const idVec3 &end );
	bool DodgeEvasion( idEntity &shooter, const idVec3 &start, const idVec3 &end );
	static bool AreAllies( const idActor &a, const idActor &b );
	bool StartSpeederRollJK3( const char *clip, int hold );
	bool ApplySpecialMoveDelta( idVec3 &delta, float speedScale );
	bool RearAttackWatchPoint( idVec3 &point );
	bool ReadBladeSocket( idVec3 &base, idMat3 &axis );
	void RefreshPickupHilts( bool equip );
	void ClearOffhandBladeJK3( );
	void SetMatchedSaberStyleSP( int style );
	bool SetSaberActive( bool active );
	void SaberEnemyChanged( idEntity &opponent, bool first );
	int LocomotionStyle( ) const;
	const char *SaberGait( const char *current );
	void ControlledSaber( const usercmd_t &cmd );
	void RequestControlledTaunt( jkx::taunt_t taunt );
	bool UpdateControlledTaunt( const usercmd_t &cmd );
	void ClearControlledTaunt( );
	jkxSaberMoveController &HeldMoves( ) {
		return saberMoves;
	}

	bool CanGuardHeldBlade( ) const;
	bool SaberInFlight( ) const;
	bool WeaponBusy( ) const;
	static bool KnocksAwayFlyingBlade( const idEntity *actor, bool academy );
	void KnockAwayThrow( const idEntity &defender );
	static void PresentHiltDeflection( idEntity &deflector, const idVec3 &position );
	static bool DeflectThrownHilt( idEntity *hit, const idVec3 &position, const idActor *owner = NULL );
	bool LoseHeldSaber( const idVec3 &velocity, const char *reason, bool dying = false );
	bool DropSaberScriptSP( const idVec3 &position );
	void RemoveScriptSaber( );

	idAnimatedEntity *SaberMarkHilt( int index ) const {
		return index >= 8 ? OffhandHilt( ) : hilt.GetEntity( );
	}
	bool TransferHeldHilt( idAnimatedEntity &hand );
	bool TraceBreakableHilt( const idVec3 &start, const idVec3 &end, float radius, float &fraction );
	void ReplaceBrokenSaber( bool sword );
	jk2::lockInput_t LockInput( int remaining, bool held ) const;
	bool PushLockOpponent( idActor &opponent );
	static void RecordOpponentDeath( idEntity *killer, idActor &victim );
	bool PlayParryKnockdown( );
	bool PlayStaffKnockdown( int fall );
	bool StopKnockdownJK3( const idVec3 &direction );
	bool PlayReleaseFallJK3( const char *clip, int fall, int duration );
	int PlayLockPushedVoice( int variant );
	bool PlayBladeReaction( jkx::saberMoveName_t move, bool broken );
	void RecordSaberEvent( jk2::saberEventFlag_t event );
	bool ResistLightning( );
	int LightningParryDelay( ) const;
	static void ReactToProtectedThrowTargets( idActor &caster, bool pull, float range );
	bool PlayThrowResistance( idActor &caster, bool pull, bool noPenalty );
	static bool PlayPlayerThrowResistance( idActor &caster, idPlayer &player, bool pull, int rank );
	bool ReceiveForceThrow( idActor &caster, bool pull, int rank );
	bool TakeSaberJK3( idActor &receiver, int rank );
	void ForceKnockdown( idActor &caster, bool pull, bool strong, bool breakLock = true );
	bool RepelGrip( idActor &caster, int gripRank );
	bool BreakGrip( idActor &caster );
	bool RepelDrain( idActor &caster, int rank );
	bool BreakForceJK3( idActor &caster, bool drain, bool grab );
	void RageJK3( );
	void RageStopJK3( );

	void AmbushSP( );
	jk2::jediRank_t Rank( ) const;

	float CurrentBladeLength( ) const;

protected:
	void OnDeath( ) override;
	void Event_PostSpawn( ) override;
	bool MoveToEnemy( ) override;
	bool CheckForEnemy( bool useFov, bool force ) override;
	void ReconsiderEnemy( idEntity &opponent, jk2::jediAttack_t request );
	bool CanMove( ) const override;
	bool CanTurn( ) const override;
	bool UpdateRunStatus( ) override;

private:
	bool AttackRollJK3( bool attack );
	bool TryForwardRollJK3( bool landing, bool running );
	bool StartRollJK3( const char *clip, int hold );
	bool PlayControlledTaunt( const char *clip );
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
		ATTACK_BOUNCE,
		KNOCKDOWN,
		GETTING_UP,
		WALL_EVASION
	};

	jkxSaberMoveController saberMoves;
	const char			  *friendlyPainSound = NULL;
	jk2::painSource_t	   painSource = jk2::painSource_t::ORDINARY;
	bool ReactToPainSource( jk2::painSource_t source, idEntity *inflictor, idEntity *attacker, int damage,
							const idVec3 &direction, int location );
	bool IsShadowtrooper( ) const;
	void SetCloaked( bool active );
	void CheckCloak( );
	int BehaviorInterval( ) const;
	void VictorySpeech( );
	static void PlayDeflectSound( jkxNPC &actor );
	void PursuitSpeech( idEntity &opponent, int reach, bool hunting );
	void IgniteBlade( const idEntity *enemy, bool finishingGesture );
	void PlayBladeSwitchSound( bool active, s_channelType channel );
	void BattleTaunt( const idEntity &opponent );
	bool UpdateGloat( bool decide );
	bool FindFollowerEnemy( );
	bool CheckAmbushPlayer( idPlayer &player );
	void ReleaseCeilingHold( );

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
		int			energyRequired;
	};

	static const forceMove_t forceMoves[ FORCE_POWER_COUNT ];
	bool RejectPhase( const char *clip, const char *reason ) const;
	bool StartPhase( phase_t phase, const char *clip, bool loop = false, bool mobile = false,
					 jkx::saberMoveName_t			 move  = jkx::LS_NONE,
					 jkxSaberMoveController::event_t event = jkxSaberMoveController::ADVANCE );
	void SaberDroidJK3( );
	void SaberDroidPatrolJK3( );
	void SaberDroidAttackJK3( );
	void UpdateWallRun( );
	bool UpdateSpinFlip( float &yaw );
	bool applyingFlipYaw = false;
	void JumpOffGroundActor( );
	void JumpFromSupport( const idActor &actor, const char *clip );
	void PlayJumpTakeoff( int forward, int right, bool charged );

	struct jumpCommand_t {
		idVec3 velocity;
		int	   forward;
		int	   right;
		int	   charge;
	};

	jumpCommand_t *combatJump = NULL;
	void ApplyJumpCommand( const jumpCommand_t &command, bool chase, bool specialAttack );
	bool JumpOffRunningWall( int side, const idAnimBlend &legs );
	void SetDefenseTimers( jk2::jediDefense_t defense, bool missile = false );
	bool CanFlipOver( idEntity &target, const idVec3 &forward ) const;
	jkx::saberMoveName_t ChooseFlipAttack( );
	bool EvasionJumpClear( const idVec3 &launch, const char *&reason );
	bool JumpTrajectoryClear( const idVec3 &launch, const idEntity *landingTarget, const char *&reason,
							  float gravityScale = 1.0f );
	bool CanStrongJump( bool midCut, bool advance );
	bool TryForcePower( bool &attackPressed );
	bool ForceBlockedSP( forcePower_t power );
	bool JediForceJK3( idActor &target, float reach );
	void BeginCloseDrainJK3( idEntity &opponent );
	static bool ResistPoseUsesBothChannels( idActor &actor );
	bool HoldingStrongGrip( ) const;
	bool PlayerResistsThrow( idPlayer &player, bool pull, int rank );
	bool ResistJediThrow( idActor &caster, bool pull, int rank );
	void HoldForceThrow( bool pull, bool torsoOnly );
	bool StartForcePower( forcePower_t power, idActor *target, int rank );

	bool StartForcePower( forcePower_t power, idActor &target, int rank ) {
		return StartForcePower( power, &target, rank );
	}
	void UpdateForcePower( );
	void ReleaseGripTarget( );
	void EndForceChannel( bool playRelease );
	bool ForceTrace( const idActor &target, float range ) const;
	void UpdateThrownSaber( );
	idAngles ThrowViewAngles( );
	idVec3 ThrownSaberAim( const idVec3 &hand, float distance );
	void UpdateDroppedHilt( idVec3 &position, const idVec3 &hand );
	bool RequestsHiltPickup( ) const;
	bool SaberThrowButton( ) const;
	void DropThrownHilt( const idVec3 &position, const idVec3 &velocity, bool fromHand = false );
	void PresentThrownHilt( idAnimatedEntity &weapon, const idVec3 &position, bool returning );
	bool ActiveOffhandJK3( ) const;
	bool SaberUnavailable( ) const;
	static bool ReadLitThrow( const idActor &actor, idVec3 &position, idVec3 &direction, bool includeReturning );
	void ClearThrownSaber( );
	void PresentBlade( const idVec3 &base, const trace_t &solid, float extension = 1.0f );
	bool StartMove( jkx::saberMoveName_t			move,
					jkxSaberMoveController::event_t event = jkxSaberMoveController::ADVANCE );
	float EnemyDistance( const idEntity &target, idVec3 *direction = NULL ) const;
	void FaceDuelOpponent( const idEntity &target );
	void CheckEnemyMovement( idEntity &opponent );
	bool QuickReactions( ) const;
	bool FastParryJK3( ) const;
	bool StartSpecialJK3( const char *clip, const char *sound, int extra );
	bool InSpecialMoveJK3( );
	bool CultistDestroyer( ) const;
	void DestroyerAttackJK3( idEntity &opponent );
	void DestroyerFinishJK3( );
	bool DecideKickJK3( idEntity &opponent, bool multi );
	bool PlayQueuedKickJK3( );
	bool TryKataJK3( bool focus );
	bool TrySpecialJK3( idEntity &opponent );
	void ScepterDamageJK3( bool slam );
	void ScepterSlamJK3( const idVec3 &impact, int skill );
	void EndSpecialJK3( );
	bool UpdateTwinsJK3( bool due );
	void HoldTwinPoseJK3( int anim, bool restore );
	bool FinishTwinHealJK3( bool rise );
	bool RechargeSwordJK3( );
	int ReCalcParryTime( jk2::jediDefense_t defense, int torsoRemaining ) const;
	stateResult_t State_Legs_SaberDuck( const stateParms_t &parms );
	bool LateralEvasionActive( );
	stateResult_t State_Legs_JediJump( const stateParms_t &parms );
	stateResult_t State_Legs_SaberEvasion( const stateParms_t &parms );
	stateResult_t State_Legs_SaberSpin( const stateParms_t &parms );
	stateResult_t State_Legs_ForceThrow( const stateParms_t &parms );
	stateResult_t State_Legs_SaberPain( const stateParms_t &parms );
	void PlaySaberPain( int anim );
	stateResult_t State_Torso_SaberMove( const stateParms_t &parms );
	void Aggression( int change );
	void CombatIdle( idEntity &opponent );
	void ConsumeSaberEvents( );
	int FixedSaberStyle( ) const;
	int SaberStyleJK3( int requested ) const;
	void UpdateSecondBlade( float extension, bool damaging );
	idAnimatedEntity *OffhandHilt( ) const;
	jkxSaberPresentation secondBlade;
	void AdjustSaberAnimLevel( int requested );
	void CheckDecreaseSaberAnimLevel( bool attacking );
	void RateNewEnemy( const idEntity *target );
	jkx::saberMoveName_t SaberAttackForMovement( );
	jkx::saberMoveName_t AttackForEnemyPos( bool positional );
	jkx::saberMoveName_t SaberAttackFromQuad( jkx::saberQuadrant_t from );
	bool TryFootwork( idEntity &target, bool chosePower, int forceDirection = 0 );
	int RequestStrafe( idEntity &target, int forward, bool walking );
	void ApplyStrafe( idEntity &target, int forward, int right );
	bool PushGripCaster( idActor &caster );
	bool StrafeDestination( int forward, int right, idVec3 &destination, bool *drop = nullptr );
	bool MoveDuelStep( idEntity &target, int forward, int right, idVec3 &destination );
	bool CanCounter( jkx::saberMoveName_t move ) const;
	void TryAttack( jk2::jediAttack_t request );
	jk2::jediAttack_t AttackDecide( idEntity &target );
	phase_t CombatPhase( ) const;
	void ReadIncomingSwing( bool decide );
	void StartBackOffJK3( idEntity &opponent, int duration, bool spin );
	bool EvadeSpecialJK3( );
	bool SaberBlockAt( const idVec3 &incoming, const idVec3 &motion, float distance, bool missile );
	void SaberStartMissileBlockCheck( );
	bool SaberBlockGo( idEntity &attacker, const idVec3 &base, const idVec3 &tip, const idVec3 &baseDelta,
					   const idVec3 &tipDelta );
	bool EvasionSaber( idActor &opponent, bool attacking );
	void RequestEvasionPush( idActor &opponent );
	bool JumpWithClearance( int charge, const idVec3 &horizontal, bool chase, bool delayChase = true,
							const idEntity *landingTarget = NULL );
	bool ClearPathToSpot( const idEntity &target, const idVec3 &dest );
	bool FaceChaseGoal( const idEntity &opponent );
	bool FaceChaseGoal( const idVec3 &spot );
	bool Jumping( const idVec3 &goal, int now );
	void FollowLeaderJump( idActor &guide );
	bool TryJumpChase( const idVec3 &goal, idEntity *goalEntity, bool chasingHilt = false, bool allowShortJump = true );
	void ApplyChaseCommand( );
	bool Hunt( idEntity &opponent, bool chaseAllowed );
	void CombatTimersUpdate( idEntity &opponent );
	bool CombatDistance( idEntity &opponent, bool holdingGrip );
	void TimersApply( idEntity &opponent );
	jk2::jediAttack_t Combat( idEntity &opponent );
	void UpdatePhase( jk2::jediAttack_t request );
	float UpdateBladeTravel( );
	void UpdateBlade( );
	bool ReadBlade( idVec3 &base, trace_t &trace, float length );
	bool ReadBlade( idVec3 &base, trace_t &trace );
	float MaxBladeLength( ) const;
	bool heldSaberInWater = false;


	jkxSaberPresentation		  presentation;
	idEntityPtr<idAnimatedEntity> hilt;
	idEntityPtr<idEntity>		  rangedThreat;
	idEntityPtr<idEntity>		  observedAttacker;
	idVec3						  observedBase	   = vec3_origin;
	idVec3						  observedTip	   = vec3_origin;
	int							  saberThrowStart  = -1;
	qhandle_t					  forceArcHandle   = -1;
	qhandle_t					  thrownHiltHandle = -1;
	phase_t						  tactic		   = READY;
	int							  saberAnimLevel   = 5;
	int							  phaseStart	   = 0;
	int							  phaseEnd		   = 0;
	int							  nextAttack	   = 0;
	bool						  counter		   = false;
	int							  traceTakeoffTime = -1;
};
