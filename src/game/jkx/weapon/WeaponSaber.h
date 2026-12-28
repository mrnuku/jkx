// Copyright (C) 2026 JKX
#include "SaberOffense.h"
#include "SaberPresentation.h"
#include "SaberMoveController.h"
#include "SaberLength.h"
#pragma once

namespace jkx {
void PresentExtraFlightBlade( idActor &owner, idAnimatedEntity &hilt, const idDict &profile,
							  const renderEntity_t &model, jkxSaberMoveController &moves, jkxSaberPresentation &effect,
							  int index, float length, const idVec3 &tint, const idVec3 &position, bool returning );
}

class jkxWeaponSaber : public rvWeapon {
public:
	static void RegisterCommands( );
	CLASS_PROTOTYPE( jkxWeaponSaber );

	~jkxWeaponSaber( ) override;
	void Spawn( );
	void Think( ) override;
	void UpdateHeldPresentation( );
	void ClearRemotePresentation( );
	void CleanupWeapon( ) override;

	bool RollStabActive( ) const {
		return saberMoves.Current( ) == jkx::LS_ROLL_STAB && saberMoves.StartTime( ) <= gameLocal.time &&
			   saberMoves.Committed( );
	}

	bool TryRollStab( bool forward, int remaining, int &power );
	bool RiderAttack( bool animal, const char *pose, bool attack, int rightMove, bool trace );
	void EndRiderAttack( );
	static void AdjustSaberAttackStates( idPlayer &player );
	static bool CanRollFromSoulCal( idPlayer &player );
	static bool RestrictsMovement( const idPlayer &player, const char *flag );
	static bool UsingForceInFlight( const idPlayer &player );
	bool GuardBolt( ) override;
	static idAI::saberBoltContact_t DeflectBolt( idPlayer &player, idEntity *shooter, const trace_t &impact,
												 const idVec3 &incoming, idVec3 &outgoing, bool canReflect );

	jkxSaberMoveController &HeldMoves( ) {
		return saberMoves;
	}

	float CurrentBladeLength( ) const;
	float BladeLightFractionSP( ) const;
	int MoveStyle( ) const {
		return moveStyle;
	}

	static int MovementSpeed( idPlayer &actor, bool grounded, bool recovering );
	bool CanGuardHeldBlade( ) const;

	bool HeldForLightning( ) const {
		return flight == FLIGHT_HELD;
	}
	bool HoldingGuard( ) const;
	bool PlayParryKnockdown( );
	static int PlayerPain( idPlayer &player, const char *damageDefName, int damage, int priorDebounce );
	static void PlayerPainEvent( idPlayer &player, int health );
	bool PlayThrowReaction( const char *clip );
	bool PlayBladeReaction( jkx::saberMoveName_t move );
	bool PlayGuard( const char *clip, bool broken );
	void AdvanceRemoteWindup( );
	bool RemoteStrikeReleasesLegs( const usercmd_t &cmd ) const;

	int AttackCommandTime( ) const {
		return attackCommandTime;
	}
	bool ReplayReleasedCut( jkx::saberMoveName_t strike, int start, int style );
	bool ReadReplayBlade( const idVec3 &modelOrigin, const idMat3 &modelAxis,
						  jkxSaberMoveController::replayBlade_t &sample, int index );
	bool ReadBladeSocket( idVec3 &origin, idMat3 &axis, const idVec3 *modelOrigin = NULL,
						  const idMat3 *modelAxis = NULL, int index = 0 );
	bool ReadAttackingBlade( idVec3 &base, idVec3 &tip );
	bool ReadThrow( idVec3 &position, idVec3 &direction, bool includeReturning ) const;
	void ReturnSaber( );
	void KnockAwayThrow( const idEntity &defender );
	bool LoseHeldSaber( const idVec3 &velocity, bool dying = false );
	bool DropSaberScriptSP( const idVec3 &position );

	idAnimatedEntity *SaberMarkHilt( int index ) const {
		// The player's offhand is a render entity, not an idEntity.
		return index >= 8 ? NULL : GetWorldModel( );
	}
	void ReleaseLooseHilt( );
	bool InterceptsMelee( const idVec3 &start, const idVec3 &contact, idVec3 &crossing );
	void StopSwing( );
	void QueueNetworkGuard( jkx::saberMoveName_t move, int time );
	void WriteHeldMove( idBitMsgDelta &msg ) const;
	static void ReadHeldMove( jkxWeaponSaber *saber, const idBitMsgDelta &msg, int snapshotTime, bool rejected );
	void InterruptMoveForForceThrow( );
	void InterruptDualJumpAttack( );
	bool PrepareDualJumpJK3MP( const idPhysics_Player &physics );
	bool SetSaberActive( bool active );
	static void RemoveScriptOffhandJK3( idPlayer &actor );
	bool ToggleSaber( ) override;
	void ExtinguishForMeditation( );
	static void StorePlayerStyle( idDict &state );
	static void RestorePlayerStyle( const idDict &state );
	static void SaveEquipped( const idPlayer &player, idSaveGame *savefile );
	static void RestoreEquipped( idPlayer &player, idRestoreGame *savefile );
	void BindRestoredModels( idPlayer &player );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	int OffenseRank( ) const;
	bool UpdateHandMount( );
	void PresentBlade( );
	void ClearAdditionalBlades( bool offhandOnly = false );
	void PresentAdditionalBlades( int viewID );
	void UpdateBladeLengths( bool restoring = false );
	const idDict		   *bladeProfile[ 2 ]	  = { };
	jkx::bladeTravelJK3MP_t arenaTravel[ 2 ][ 8 ] = { };
	int						bladeFinish[ 2 ][ 8 ] = { };
	float ProfileLength( int slot, int blade, float maximum ) const;
	float AlertBladeLength( float *longest = NULL ) const;
	idAnimator			 *offhandPose				 = NULL;
	qhandle_t			  offhandHandle				 = -1;
	jkxSaberPresentation *additionalBlades[ 2 ][ 8 ] = { };
	bool LaunchSaber( );
	void UpdateGuidingPose( );
	void ReleaseGuidingPose( );
	void RunThrownSaber( );
	void PresentNetworkFlight( );
	void TraceOffhand( const char *source, int time ) const;
	void PresentNetworkGuard( );
	void ClearNetworkGuard( );
	int					 guardPose	  = 0;
	int					 guardEnd	  = 0;
	int					 guardContact = 0;
	jkx::saberMoveName_t pendingGuard = jkx::LS_NONE;
	void PresentThrownBlade( idAnimatedEntity &hilt, const idVec3 &position, const idAngles &angles );
	void DropHilt( const idVec3 &position, const idVec3 &velocity );
	void UpdateDroppedHilt( idVec3 &position, const idVec3 &hand );
	bool PresentFlyingHilt( idAnimatedEntity &hilt, const idVec3 &position, const idAngles &angles, idVec3 &base,
							idMat3 &axis );
	void ClearThrow( );
	void ClearReturnPulse( );
	void PresentReturnPulse( const renderEntity_t &model );
	idVec3 ThrowTarget( int rank, const idVec3 &hand, idActor *&target ) const;
	bool FirstPersonView( ) const;
	bool PresentFirstPersonHilt( );
	void ClearFirstPersonHilt( );
	void ClearExtraPrimary( );

	void ClearBlade( bool playOff );
	void SetBladeTravel( bool extend, bool playPose = true, const idVec3 *soundOrigin = NULL );
	bool TraceBlade( idVec3 &base, idVec3 &tip, trace_t &trace );
	void PresentContact( const idVec3 &base, const idVec3 &tip, const trace_t &trace, bool striking );
	const char *SelectSpecial( int style, idVec3 &velocity ) const;
	bool StartSpecial( const char *clip, const idVec3 &velocity, int rank );
	bool StartMove( jkx::saberMoveName_t			move,
					jkxSaberMoveController::event_t event = jkxSaberMoveController::ADVANCE );
	stateResult_t AdvanceSaberAttack( );


	stateResult_t State_Raise( const stateParms_t &parms );
	stateResult_t State_Lower( const stateParms_t &parms );
	stateResult_t State_Idle( const stateParms_t &parms );
	stateResult_t State_Fire( const stateParms_t &parms );
	CLASS_STATES_PROTOTYPE( jkxWeaponSaber );

	enum flight_t {
		FLIGHT_HELD,
		FLIGHT_OUTBOUND,
		FLIGHT_RETURNING,
		FLIGHT_DROPPED
	};

	idInterpolate<idVec3> networkOutbound;
	int					  networkLaunchTime = 0;
	idInterpolate<idVec3> networkReturn;
	int					  networkTurnTime  = 0;
	flight_t  flight		   = FLIGHT_HELD;
	qhandle_t thrownHiltHandle = -1;
	qhandle_t			  returnPulse[ 16 ] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
	bool	  altHeld		   = false;
	bool	  flightPrevious   = false;
	idVec3	  flightOldBase	   = vec3_origin;
	idVec3	  flightOldTip	   = vec3_origin;

	jkx::saberOffense_t	 swing;
	int					 actorAttack							= 0;
	bool				 handMountReady							= false;
	int					 ignitionPose							= 0;
	bool				 bladeAudible							= false;
	jkxSaberPresentation presentation;
	qhandle_t			 firstPersonHiltHandle = -1;
	int					 lastGroundTime		= -1000;
	int					 lastStationaryTime = -1000;
	jkxSaberMoveController saberMoves;
	int					   recoveryStrikeStart	 = -1;
	int					   remoteWindupStart	 = -1;
	bool				   remoteFullWindup		 = false;
	int					   attackCommandTime	 = -1;
	int					 nextContactTime	   = 0;
	int					 travelStart		= 0;
	int					 travelDuration		= 1;
	float				 travelLength		= 0.0f;
	bool				   bladeExtending		 = false;
	void AdjustAttackJK3( idPlayer &actor );
	int					   jumpAttackFrame		 = -1;
	// Selection and admission run synchronously. Never carry a quote into a later command.
	mutable int specialPowerSP = 0;
	bool AttackRequested( ) const;
	int					   moveStyle			 = 2;
};
