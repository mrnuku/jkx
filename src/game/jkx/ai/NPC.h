// Copyright (C) 2026 JKX
#pragma once

#include "NPCPain.h"
#include "../gamesys/ShieldShell.h"
#include "../mp/Enhancement.h"
#include "../mp/FlightState.h"
#include "../jk3mp/ai/FollowRoute.h"
#include "../combat/HitRegion.h"

#include "../weapon/WeaponPresentation.h"
#include "../weapon/SaberMoveController.h"
#include "../weapon/SaberPresentation.h"
#include "../../../idlib/AutoPtr.h"

extern const idEventDef AI_LookTarget;
extern const idEventDef AI_ViewTarget;
extern const idEventDef AI_SetNamedEnemy;
extern const idEventDef AI_HoldAnim;
extern const idEventDef AI_HoldUpperAnim;
extern const idEventDef AI_PlayUpperAnim;
extern const idEventDef AI_PlayLowerAnim;
extern const idEventDef AI_PlayBodyAnim;

int ActorSideSP( const idActor &actor );
int EnemySideSP( const idActor &actor );
idEntity *ControlledEnemySP( const idActor &observer, idEntity *candidate, bool validate );

namespace jkx {
struct alertEvent_t;
enum class jediStepMP_t;
float GaitSpeed( const idDict &args, bool running, const char *defaultSpeed = NULL );
}

namespace jk2 {
enum class jediDefense_t;
struct squad_t;
bool ActorSightPose( idActor &actor, idVec3 &eyes, idVec3 *forward, bool centerOnHull );
idVec3 ActorHeadSpot( idActor &actor );
bool ActorInFOV( idActor &observer, idActor &target, const idVec3 &forward, float horizontal, float vertical,
				 bool trace = false );
bool TraceMovementHull( idAI &actor, trace_t &trace, const idVec3 &start, const idVec3 &end, const idBounds &hull,
						int mask );
bool CrouchPose( const char *clip );
bool InKnockdown( const idAnimBlend &legs, int now );
}

class jkxNPC : public idAI {
public:
	int ShotSpacingSP( ) const;
	bool HasOffhandPistolJK3( ) const;
	const char *WeaponStandJK3SP( bool busy, bool legs ) const;
	void MountPistolsJK3( );
	void RefreshScriptSaberJK3( int slot, bool remove );
	static void CheckVictoryScript( idEntity *attacker, idActor &victim );
	int ScriptGaitFlags( ) const;

	bool ScriptIgnoresEnemies( ) const {
		return combat.fl.ignoreEnemies;
	}

	bool ScriptIgnoresObstacles( ) const {
		return move.fl.ignoreObstacles;
	}
	bool SetScriptActorValue( const char *field, float value );
	void SetScriptAngles( const idAngles &angles );
	void BobaFlyStopJK3MP( );
	void StopForRemovalJK3MP( );
	void SetOrderJK3MP( const char *field, const char *name );
	bool SaberActiveJK3MP( bool automatic, bool active, bool forceOn = false );
	bool JediPowerAvailableJK3MP( const char *power, int overrideCost = 0 ) const;
	bool JediPowerStartJK3MP( const char *power );
	void JediPowerStopJK3MP( const char *power );
	void JediPowerUpdateJK3MP( );
	int JediDefendDamageJK3MP( int damage, const idEntity &attacker, const idEntity &inflictor );
	jkxSaberMoveController &ArenaSaberMoves( );
	bool ValidOpponentSP( idEntity *target );
	bool JediThrowJK3MP( idEntity &target );
	bool KnockSaberOutJK3MP( const idVec3 &base, const idVec3 &velocity, bool duelLoss = false );
	bool DeflectHiltJK3MP( idActor &defender );
	bool SameSideJK3MP( const idEntity &other ) const;
	void ApplyThrowJK3MP( int hold, bool fall, int grappleHold = 0 );
	bool SetGrapplePoseMP( const char *clip, int extraTime );
	bool GrappleChannelsMP( );
	void FaceGrapplerMP( const idAngles &angles );
	void RestoreGrappleMP( int remaining );

	int GrappleUntilMP( ) const {
		return grappleUntilJK3MP;
	}
	void SaberClash( const idVec3 &point, jkxNPC &other );
	void SetLockPoseJK3MP( int clip, int from, int frame, int start );
	void ApplyLockPoseJK3MP( );
	bool JediLockAttackJK3MP( int remaining );
	void JediFlightUpdateJK3MP( );
	void ReceiveLightningFromJK3MP( idActor &caster, int rank, bool melee, const idVec3 &direction,
									const idVec3 &impactPoint );

	const jkx::saberFlight_t &JediFlightJK3MP( ) const {
		return jediFlightJK3MP;
	}
	bool ArenaBladeJK3MP( int index, idVec3 &base, idVec3 &tip );
	void ReplayEquipmentJK3MP( int clientNum ) const;
	void SendVehicleDroidJK3MP( int clientNum ) const;
	void ReleaseVehicleDroidJK3MP( bool vulnerableOnly );
	bool JediParryingJK3MP( ) const;
	void RecordParryJK3MP( const idVec3 &point, bool counter = true );
	void JediKillJK3MP( idActor &victim );
	bool JediDodgeEvasionJK3MP( const idVec3 &point );
	bool BlockDisruptorJK3MP( const idVec3 &point, const idVec3 &normal );
	bool JediCanBlockJK3MP( const idVec3 &point, int strength ) const;

	int JediForwardJK3MP( ) const {
		return jediForwardJK3MP;
	}

	bool JediBlockAtJK3MP( const idVec3 &incoming, const idVec3 &motion, float distance, bool missile );
	bool SharesPVS( idEntity &other );
	bool StartFleeJK3MP( idEntity *enemyActor, const idVec3 &danger, int minTime, int maxTime, bool great = true );
	bool DangerJK3MP( const jkx::alertEvent_t *event, bool callForCover = false );
	void SquadOrdersJK3MP( jk2::squad_t &group );
	void StartFleeSP( const jkx::alertEvent_t &event, int minimum, int maximum );
	void OfficerResponseJK2( idEntity *opponent, bool flee );
	void ClientPredictionThink( ) override;
	bool ClientStale( ) override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;
	void MarkBehaviorJK3MP( );
	void MarkPainJK3MP( idEntity *inflictor, int damage, const idVec3 &dir, int location );
	void MarkDeathJK3MP( );
	void MarkDyingJK3MP( );
	void MarkSurfacesJK3MP( int mask );
	void SendMarkSurfacesJK3MP( int clientNum = -1 ) const;
	const idVec3 *markContact = NULL;
	void ReplayDroidHeadJK3MP( int clientNum ) const;
	void SeverBeastLimbJK3MP( jkx::hitLoc_t part, const idVec3 &point, const idVec3 &velocity );
	void BatonShockJK3MP( );
	void DamageShockJK3MP( bool demp, bool missile );
	void SendDisintegration( const idVec3 &point );
	bool ClientReceiveEvent( int event, int time, const idBitMsg &msg ) override;
	static void StaffKnockdown( idActor &victim, const idVec3 &direction, bool force = false, float strength = 300.0f,
								idEntity *attacker = NULL );
	bool UpdateAnimationHold( );
	bool CanReceiveGrapple( );
	~jkxNPC( ) override;
	bool CaptureVictimJK3( idActor &victim, const char *joint );
	idActor *HeldVictimJK3( ) const;
	bool CanReleaseVictimJK3( ) const;
	void ReleaseVictimJK3( bool dropping = true );
	void UpdateVictimJK3( );

	bool ContactFall( ) {
		return health > 0 && !IsInVehicle( ) && BeginFall( 2, false );
	}
	bool HeadsIntoFatalFall( );
	bool FlyingCreature( ) const;
	bool FlightRouteJK2( idEntity &target, idVec3 &direction );
	bool FlightRouteJK3MP( idEntity &target, idVec3 &direction );
	void MatchPlayerWeaponSP( bool initial = false );
	bool PainJK3MP( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location );
	void JawaFleeSoundJK3( );
	void CheckPainAttackerSP( idEntity *attacker );
	bool AllowPainSP( idEntity *attacker, int damage );
	const char *painDamageName = NULL;
	int MindTrickJK3MP( idPlayer &caster, int rank );
	bool LastRouteGoalJK3( idEntity &target, idVec3 &destination );
	bool DirectRouteSP( const idVec3 &destination );
	void ClearMoveGoalSP( );
	bool MoveDirectionSP( const idVec3 &destination, idEntity *goal, idVec3 &seek );
	bool MoveDirectionJK3MP( const idVec3 &destination, idEntity *goal, idVec3 &seek );
	bool TargetVisibleJK3MP( idEntity &target, bool replacement = false );
	bool CanAssignEnemy( const idEntity &candidate ) const;
	void EnemyAcquired( idEntity &target, bool first, bool scripted );
	void FallToDeath( );
	void ClearPathAfterRelocation( );
	bool BeginNavGoal( bool endWithIdle );
	bool MovingWithUpperAnim( ) const;
	void FinishPilotSidearm( );
	bool AddVoiceEventJK3MP( const char *key, int variant, int debounce, bool response = false );
	int PlayNumberedVoice( const char *key, int variant, bool interrupt = false );
	void Charm( idPlayer &caster, int duration );
	void BeginControl( );
	void EndControl( );
	void ControlCommand( const idAngles &angles, const usercmd_t &cmd, bool timed );
	bool ActivateMindTrick( );
	void Confuse( idPlayer &caster );
	void ResistMindTrick( );
	void RespondToMindTrick( idPlayer &caster );
	void UseNPC( idEntity *activator );
	bool ActivateBehaviorOrderSP( const char *name );
	bool ActivateBehaviorSlot( const char *key );
	void UseResponse( idEntity *user, bool useWhenDone );
	int ClassDamage( int damage, const idDict &definition, const char *damageDefName ) const;
	void ShieldHit( int absorbed, const idVec3 &direction, int location, idEntity *inflictor, const idDict &damageDef );
	void Hide( ) override;
	void SaberDamage( idActor &owner, const idVec3 &direction, const char *damageDef, float scale, int location,
					  jkx::hitLoc_t region );

	int SaberDamageQuarters( ) const;

	jkx::hitLoc_t SaberDamageRegion( ) const {
		return saberDamageRegion < 0 ? jkx::HL_NONE : static_cast<jkx::hitLoc_t>( saberDamageRegion );
	}

	static jk2::painSource_t ClassifyPainSource( const char *damageDef );
	bool ReceivesAlliedHit( const idEntity *attacker ) const;
	void AlliedSplashDamage( idEntity *inflictor, idEntity *attacker, const idVec3 &direction, const char *damageDef,
							 float scale, int location );

	bool IsAlliedSplash( ) const {
		return alliedSplash;
	}
	bool ApplySaberShoveDelta( idVec3 &delta, float speedScale );
	void UpdateGait( idVec3 &delta );
	bool UpdateMoveIntent( idVec3 &delta );
	bool HasForcedMoveSP( ) const;
	void ApplyFlightInputSP( );
	idVec3 DirectCommandSP( int forward, int right, float speed, bool walking ) const;
	void ApplyScriptInputSP( idVec3 &delta );
	bool UpdateGaitIntent( idVec3 &delta );
	void UpdateGaitJK3MP( idVec3 &delta );
	bool DirectGaitJK3MP( ) const;
	bool AirborneMoveJK3MP( );
	bool SeekerMoveSP( );
	void SeekerThink( );
	void SeekerPain( );
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction, int location ) override;
	void AirborneBehaviorJK3MP( bool remote );
	void AirbornePainJK3MP( idEntity *attacker, bool remote, int damage, bool pulse );
	bool MovingLegsJK3MP( ) const;
	bool UpdateAngles( );
	const char *ForwardGaitJK3MP( const char *clip );
	void PullWeaponJK3MP( idPlayer &caster, int rank );
	bool PickupWeaponJK3MP( idItem &drop );
	bool GrantItemJK3MP( const idItem &item );
	bool PickupTargetItem( idItem &item, int flags );
	static bool CanThrowActorSP( idActor &caster, idActor &receiver, bool pull, int rank );
	static void ResistFakePush( idActor &caster, idActor &receiver, int rank );
	static bool CanPullWeapon( idActor &caster, idActor &receiver, int rank );
	void ApplyThrowVelocity( idActor &caster, idActor &receiver, bool pull, int rank );
	int GaitBlendTime( int channel, const idAnim *next, int requested );
	const char *CrouchClip( bool moving, bool backward = false );
	static void RecordPlayerOpponent( idEntity *attacker, idEntity &victim, const char *damageDef );
	bool ReadSightPose( idVec3 &eyes, idVec3 *forward, bool centerOnHull = true );
	static idEntity *FindNavGoal( idEntity &owner, const char *goalName );
	static bool NavGoalOverlapsAt( const idPhysics &physics, const idEntity &goal, const idVec3 &origin );
	CLASS_PROTOTYPE( jkxNPC );
	CLASS_STATES_PROTOTYPE( jkxNPC );
	void Spawn( );
	void Think( ) override;
	void ThinkMatchPaused( int deltaMsec ) override;
	using idAI::Collide;
	bool Collide( const trace_t &collision, const idVec3 &velocity ) override;
	bool GetMasterPosition( idVec3 &origin, idMat3 &axis ) const override;
	void Present( ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;


protected:
	static void PlayFallPose( idActor &victim, int fall );
	void VictoryLineSP( );
	bool DelayedVictoryJK3( );
	void UpdatePatrolOrder( );
	bool CheckEnemySP( bool checkAlerts = true );
	bool CanAttackEnemy( idEntity &target, bool stationary );
	void RecordShotSP( jkx::weapon_t weapon, bool alternate );
	void RunAndShootSP( );
	void RunAndShootJK3MP( );
	void ChangeWeaponSP( const char *attackName );
	void TrackPursuit( );
	void UpdateBlockedNavigationJK3( );
	static constexpr float chaseSpeeds[] = { 300, 200, 400, 500, 600, 700, 800 };
	int PreferredChaseArc( const idVec3 &origin, const idVec3 &landing, idEntity *goal, float actorGravity,
						   float worldGravity );
	bool CanJumpEdgeJK3( ) const;
	bool TryJumpEdgeJK3( const idVec3 &destinationFeet, idEntity *target = NULL, bool targetHilt = false );
	bool UpdateJumpEdgeJK3( );
	void ClearJumpEdgeJK3( );
	bool alliedSplash = false;
	int	 saberDamageRegion = -1;
	void ScriptThrowJK3( bool pull, bool fake );
	void RestoreCharm( );
	void PlayResponseJK3MP( const char *soundKey, int variant );
	void Respond( idPlayer &user );
	const idRenderModel *sightModel = NULL;
	jointHandle_t		 sightJoint = INVALID_JOINT;
	idVec3				 sightOffset;
	idVec3				 sightForward;
	stateResult_t State_DefaultCombat( const stateParms_t &parms );
	void EnsureOrderLocomotion( );
	bool UpdateWeaponGoal( );
	bool SafePathExistsJK3( int destinationArea, const idVec3 &destination, const idVec3 &danger,
							float dangerDistanceSquared );
	void UpdateInfantryCombat( );
	idEntity *FindCombatPoint( const idEntity &target, int &cost ) override;
	idEntity *FindSquadPoint( const idEntity &target, int &cost, bool requireRoute );
	bool EvaluateCombatPoint( idEntity &point, const idEntity &target, int &cost ) override;
	bool RouteToFreePoint( idEntity &point, idVec3 &destination, int &area, int &cost );
	bool MoveToRetreatPoint( bool reselect = false, const idVec3 *danger = NULL, bool requireHidden = true );
	void Commander( jk2::squad_t &group );
	void UpdateSquadContact( jk2::squad_t &group );
	void StartLostEnemySearch( int enemyNode, bool traceGroup );
	void AssignManeuver( jk2::squad_t &group );
	bool TransferMoveGoal( jk2::squad_t &group );
	void Event_PostSpawn( ) override;
	void SpawnJK3MP( );
	bool UpdateKnockdownJK3MP( );
	void ThrowMoveJK3MP( );
	int			throwUntilJK3MP = 0;
	const char *getupRollJK3MP	= NULL;
	int			getupStartJK3MP = 0;
	int			getupUntilJK3MP = 0;
	bool ActivateOrderJK3MP( const char *name );

	enum {
		EVENT_DROID_LOOK = idAI::EVENT_MAXEVENTS,
		EVENT_DROID_HEAD_OFF,
		EVENT_SABER_ON,
		EVENT_SABER_OFF,
		EVENT_HILT_FLIGHT,
		EVENT_CLOAK_ON,
		EVENT_CLOAK_OFF,
		EVENT_SABER_CLASH,
		EVENT_SABER_LOCK_POSE,
		EVENT_RANCOR_SHAKE,
		EVENT_DISINTEGRATE,
		EVENT_VEHICLE_DROID,
		EVENT_BATON_SHOCK,
		EVENT_NPC_SHIELD_HIT,
		EVENT_BODY_POWER,
		EVENT_DROID_POSE,
		EVENT_MARK_SURFACES,
		EVENT_RETICLE,
		EVENT_BEAST_LIMB
	};

	static_assert( EVENT_BEAST_LIMB < 256 );
	jkx::hitLoc_t beastLimbJK3MP		= jkx::HL_NONE;
	bool		  beastLimbPendingJK3MP = false;
	bool ReceiveBeastLimbJK3MP( const idBitMsg &msg );
	void PresentBeastLimbJK3MP( );

	void SendReticleJK3MP( int clientNum ) const;
	bool ReceiveReticleJK3MP( int time, const idBitMsg &msg );
	int reticleSyncTime = -1;
	void SendBodyPowerJK3MP( int clientNum ) const;

	jkx::shieldShell_t shieldShell;
	jkx::shieldShell_t bubbleShell;
	void PresentShield( );

	int lockAnimJK3MP  = 0;
	int lockFromJK3MP  = 0;
	int lockToJK3MP	   = 0;
	int lockStartJK3MP = -1;
	void SendLockPoseJK3MP( int client ) const;
	int jediClashTime = -1;
	int jediClashPeer = ENTITYNUM_NONE;
	void PresentClashJK3MP( const idVec3 &point, int time );
	void ActorLookJK3MP( );
	void AdjustDroidFlight( idVec3 &velocity );
	void DroidHeadOffJK3MP( );
	void HideDroidHead( );
	void MoveDroidEye( );
	void DroidLookSP( jointHandle_t skull );
	void SendDroidPoseJK3MP( int clientNum ) const;
	void SendActorLookJK3MP( int clientNum ) const;
	void ApplyDroidPoseJK3MP( );
	int		 droidPoseTime	  = -1;
	idAngles droidEye		  = ang_zero;
	float	 droidYaw		  = 0.0f;
	int		 actorLookSpawn	  = 0;
	int		 actorLookMessage = -1;
	int		 actorLookUntil	  = 0;
	int		 actorLookStep	  = -1;
	float	 actorHeadYaw	  = 0.0f;
	void Event_UseNPC( idEntity *activator );
	void OnTouch( idEntity *other, trace_t *trace ) override;
	idEntityPtr<idEntity> touchedGoalJK3MP;
	idEntityPtr<idEntity> touchedByJK3MP;
	void UpdateGoalJK3MP( );
	void IdleJK3MP( );
	int					  blockedMovesJK3MP = 0;
	jkx::arenaRoute_t	  routeJK3MP;
	idVec3				  routeGoalJK3MP = vec3_origin;
	idEntityPtr<idEntity> activeGoalJK3MP;
	int					  sidestepHoldJK3MP	 = 0;
	int					  sidestepRightJK3MP = 0;
	int					  blockedCheckJK3MP	 = 0;
	void Event_BeginJK3MP( );
	void ThinkJK3MP( );
	void RateNewEnemyJK3MP( const idEntity &target );
	void JediErosionJK3MP( int amount = -1 );
	void JediPainJK3MP( idEntity *attacker );
	void JediDestroyerJK3MP( );
	void JediDestroyerAttackJK3MP( int reach );
	void JediDestroyerFinishJK3MP( );
	void JediDestroyerLoopJK3MP( bool active );
	void JediCloakJK3MP( bool active );
	void PresentCloakJK3MP( );
	const idDeclSkin *jediCloakSkin	   = NULL;
	const idDeclSkin *jediOriginalSkin = NULL;
	bool JediAmbushJK3MP( );
	void JediDropJK3MP( bool pain );
	bool JediVictoryJK3MP( bool fett );
	idEntityPtr<idActor> jediVictimJK3MP;
	void JediBehaviorJK3MP( );
	void JediAdjustStyleJK3MP( int requested );
	void JediEquipmentStyleJK3MP( );
	void JediWeaponCommandJK3MP( );
	void JediCombatEventsJK3MP( );
	jkx::jediStepMP_t JediCombatDistanceJK3MP( idEntity &target, int reach, bool enemyGrounded );
	bool JediPowerHoldJK3MP( );
	bool JediArcJK3MP( const idVec3 &eye, const idVec3 &forward, bool drain, int rank );
	bool jediAltAttackJK3MP = false;
	void JediGripJK3MP( );
	void JediRageJK3MP( );
	void JediMatchSpeedJK3MP( idEntity &target );
	bool JediLongPowerJK3MP( );
	bool JediHandPowerJK3MP( int reach );
	void JediApplyPowersJK3MP( );
	bool JediAttackDecideJK3MP( idEntity &target, int reach );
	void JediCombatIdleJK3MP( idEntity &target, int reach );
	void JediFinishAttackJK3MP( );
	void JediBattleTauntJK3MP( idEntity &target );
	jkx::enhancementMP_t			  jediEnhancementJK3MP;
	idAutoPtr<jkxSaberMoveController> arenaSaberMoves;

	struct arenaHilt_t {
		idAnimator						pose;
		idVec3							origin;
		idMat3							axis;
		qhandle_t						handle = -1;
		idAutoPtr<jkxSaberPresentation> blades[ 8 ];
		~arenaHilt_t( );
	};

	idAutoPtr<arenaHilt_t> arenaHilts[ 2 ];
	jkx::saberFlight_t	   jediFlightJK3MP;
	int					   jediFlightSyncTime = -1;
	int					   jediFlightWound	  = 0;
	idEntityPtr<idEntity>  jediDownedHilt;
	int					   jediRetrieveAfter = 0;
	bool JediDetachHiltJK3MP( const idVec3 &base, const idVec3 &velocity, const idAngles &angles );
	bool JediRecoverHiltJK3MP( );
	bool JediLockedJK3MP( ) const;
	void UpdateFlightGuardJK3MP( );
	void SendJediFlightJK3MP( int client ) const;
	bool ReceiveJediFlightJK3MP( int time, const idBitMsg &msg );
	void JediFlightDamageJK3MP( int direct, float distance );
	void PoseFlightJK3MP( arenaHilt_t &hilt, const idDict &def );
	void PresentHiltsJK3MP( );
	bool PoseHiltJK3MP( int slot, const idDict &def );
	void ReplayActorEventJK3MP( int clientNum, int event ) const;
	bool				 jediAttackJK3MP  = false;
	jkx::saberMoveName_t jediCounterJK3MP = jkx::LS_NONE;
	jkx::saberMoveName_t jediParriedJK3MP = jkx::LS_NONE;
	void JediPatrolJK3MP( );
	void JediFollowJK3MP( );
	void FollowLeaderJK3MP( idActor *guide, bool jedi );
	void FollowerFireJK3MP( idActor &target );
	void GuardLeaderJK3MP( );
	void AlliedPatrolJK3MP( );
	bool ApplyOrderJK3MP( int requested, bool scripted );
	bool JediStepJK3MP( const idVec3 &spot, bool request, bool retreat, bool contact, bool useSeek );
	void JediPursueJK3MP( idEntity &target, bool destroyer = false );
	void JediCheckEnemyMovementJK3MP( idEntity &target, float distance );
	bool JediMoveClearJK3MP( int forward, int right, bool reset );
	bool JediStrafeJK3MP( idEntity &target, bool defensive = false );
	bool JediProjectBladeJK3MP( idActor &target, const idVec3 &oldBase, const idVec3 &oldTip );
	void JediEvasionJK3MP( idActor &target, const idVec3 &heading, const idVec3 &direction, float distance );
	void JediMissileJK3MP( );
	jk2::jediDefense_t JediFlipJK3MP( float side, bool occupied, bool attacking );
	void JediWallRunJK3MP( );
	idEntityPtr<idActor> jediBladeOwnerJK3MP;
	idVec3				 jediBladeBaseJK3MP = vec3_origin;
	idVec3				 jediBladeTipJK3MP	= vec3_origin;
	int					 jediBladeTimeJK3MP = 0;
	int					 jediChargeJK3MP	= 0;
	bool				 jediDuckJK3MP		= false;
	void JediTimersApplyJK3MP( );
	void JediGaitJK3MP( idVec3 &delta );
	bool jediLastMacroJK3MP = false;
	int	 jediForwardJK3MP	= 0;
	int	 jediRightJK3MP		= 0;
	int	 jediUpJK3MP		= 0;
	bool jediCommandJK3MP	= false;
	bool jediMacroJK3MP		= false;
	bool JediWatchPointJK3MP( idVec3 &point );
	idEntityPtr<idEntity> jediFocusJK3MP;
	idEntityPtr<idEntity> jediBlockedGoalJK3MP;
	idVec3				  jediBlockedDestJK3MP = vec3_origin;
	bool				  jediRetreatJK3MP	   = false;
	void BobaBehaviorJK3MP( );
	bool SleepJK3MP( );
	bool InvestigateJK3MP( bool active );
	bool InvestigationLookJK3MP( idVec3 &point );
	idEntity *InvestigationPointJK3MP( const idVec3 &suspicion );
	bool TransferMoveGoalJK3MP( jkxNPC &other );
	void CheckScoutArrivalJK3MP( bool visible, bool clear, bool recovering );
	void TouchWeaponsJK3MP( );
	bool RecoverWeaponJK3MP( );
	void HoldPositionJK3MP( );
	void OrderFireJK3MP( idActor &target, const idVec3 &muzzle, const idVec3 &aim );
	void NavigationFireJK3MP( );
	bool UpdateRetreatJK3MP( );
	bool InfantryBehaviorJK3MP( );
	bool EmplacedBehaviorJK3MP( );
	void SniperBehaviorJK3MP( );
	bool SpecialistPointJK3MP( idEntity &target );
	void SpecialistPatrolJK3MP( bool sniper );
	bool SpecialistArrivalJK3MP( bool visible, float distanceSq, bool sniper );
	bool GrenadierBehaviorJK3MP( );
	bool GrenadierMoveJK3MP( idEntity &target, bool visible, bool clear, float distanceSq, bool thermal,
							 bool &faceEnemy );
	bool FireGrenadierJK3MP( idEntity *target );
	void ShootInfantryJK3MP( jkx::weapon_t weapon, bool alternate, bool guided, const idVec3 &eyes,
							 const idVec3 &muzzle, const idVec3 &aim );
	bool InfantryPatrolJK3MP( );
	bool JediJumpingJK3MP( idEntity *goal );
	bool JediFacingJumpJK3MP( idEntity &goal, const idVec3 &spot );
	bool JediTryJumpJK3MP( idEntity *target, const idVec3 &spot );
	void BobaFlyJK3MP( idEntity &target, const idVec3 &spot, bool visible );
	void BobaFireDecideJK3MP( idEntity &target, const idVec3 &spot, bool visible, bool sniper, const idVec3 &aimPoint );
	void BobaFlameJK3MP( );
	bool CreatureBehaviorJK3MP( );
	bool HoldCreatureGoalJK3MP( ) const;
	void BeastBehaviorJK3MP( bool rancor );
	void BeastAttackJK3MP( bool rancor, float distance, bool charge );
	void BeastContactJK3MP( const char *joint, bool grab, bool smash, bool bite, bool backhand );
	bool BeastRoarJK3MP( bool rancor );
	void CreatureAttackJK3MP( bool mine, float height );
	void CreatureContactJK3MP( bool mine, int damage );
	bool RunBehaviorJK3MP( bool waiting );
	bool CheckEnemyJK3MP( bool checkAlerts = true );
	bool CheckClassicEnemyJK3MP( );
	bool SpotWouldTelefragJK3MP( );
	int firstThinkJK3MP = 0;
	int					  grappleUntilJK3MP	   = 0;
	int					  grappleStartJK3MP	   = 0;
	int					  grappleAnimJK3MP	   = 0;
	int					  nextSenseJK3MP	   = 0;
	int					  lookForNewEnemyJK3MP = 0;
	int					  idleNoiseJK3MP	   = 0;
	int					  angryNoiseJK3MP	   = 0;
	idEntityPtr<idEntity> previousEnemyJK3MP;
	bool ValidEnemyJK3MP( idEntity &candidate, bool retaining ) const;
	bool SomeoneLookingJK3MP( );
	idEntity *FindNearestEnemyJK3MP( bool checkAlerts = true );
	idEntity *PickEnemyJK3MP( bool findPlayersFirst = false );
	void PerceptionJK3MP( );
	void InitAllyBehavior( );
	virtual void ThinkNPC( );
	void FollowLeaderUpdateEnemy( );
	void FollowLeaderUpdateLeaderJK3( );
	void StandGuardWithoutLeader( );
	bool AcademyBehavior( ) const;
	static const char *ForwardGaitAlias( const char *clip );
	bool DoDormantTests( ) override;
	virtual bool UsesDefaultSleep( ) const;
	void CheckAttackScript( );
	void ActivatePainBehavior( idEntity *attacker ) override;
	void UpdateFleeOrder( );
	virtual bool CheckSurrender( );
	bool TrySurrender( );
	bool CanSurrenderJK3( ) const;
	bool Surrender( );
	void Disarm( );
	using idAI::PerformAction;
	bool PerformAction( rvAIAction *action, checkAction_t condition, rvAIActionTimer *timer = NULL ) override;
	bool CheckActions( ) override;
	bool CheckPainActions( ) override;
	stateResult_t State_Legs_Pain( const stateParms_t &parms );
	void OnStopAction( ) override;
	bool Attack( const char *attackName, jointHandle_t joint, idEntity *target,
				 const idVec3 &pushVelocity = vec3_origin ) override;
	idProjectile *AttackRanged( const char *attackName, const idDict *attackDict, jointHandle_t joint, idEntity *target,
								const idVec3 &pushVelocity ) override;
	bool CheckAction_RangedAttack( rvAIAction *action, int animNum ) override;
	void UpdateWeaponPresentation( ) override;
	void ClearWeaponPresentation( ) override;
	void BindVoiceProfile( ) override;
	void PlayCombatVoice( const char *cue ) override;
	void UpdateFace( ) override;
	bool IsHoldingPosition( ) const override;
	bool LeaderOwnsMovement( ) const override;
	bool CinematicOwnsBehavior( ) const override;
	bool GetWatchPoint( idVec3 &point ) override;
	void UpdateFollowerAim( );
	bool TeamEnemy( ) const;
	void OnEnemyChange( idEntity *oldEnemy ) override;
	void FirstContactDelay( const idEntity &target );
	bool GetFollowerAim( idVec3 &direction ) const override;
	float FollowDistance( ) const override;
	float FollowBackupDistance( float followDistance ) override;
	bool RunToLeader( float followDistance ) override;
	bool FollowLeaderBlocked( );
	bool FollowerHuntsEnemy( ) const;
	bool FollowerHoldsFire( ) const;
	bool BackAwayFromLeader( float followDistance ) override;
	bool Evade( idEntity &other );
	bool ProbeGroundMove( const idVec3 &probe, const idEntity *goal, const idEntity *contactGoal, idVec3 &destination,
						  float &travel, const char *&result, bool reset = false, int clip = CONTENTS_MONSTERCLIP );
	bool LeaderVisibleForFollow( ) override;
	bool CheckLeaderVisibility( idActor &guide );
	bool CanShootAt( idActor &target, const idVec3 &muzzle );
	bool ShouldCloseOnLeader( float distance, float followDistance ) override;
	int	 followSightFrame  = -1;
	int	 followSightLeader = -1;
	bool followSightClear  = false;
	bool UnderPlayerCrosshair( idPlayer &player ) const;
	bool ForcedMarch( ) const;
	bool CanMove( ) const override;
	void ApplyScriptMoveSpeed( idVec3 &delta ) const override;
	bool DirectionalTurnToward( const idVec3 &position ) override;
	bool UpdateRunStatus( ) override;
	static idEntity *PlayerOpponent( const idPlayer &player );
	idEntity *HostileEnemy( idEntity *candidate, bool actorsOnly = false ) const;
	float RangedWeaponDistance( ) const;
	bool CheckPlayerTeamStealth( );
	bool CheckEnemiesInSpotlightJK3( );
	bool SightLineSP( const idVec3 &eyes, const idVec3 &point, const idEntity &target );
	bool TargetVisibleSP( idActor &target, bool useFov );
	bool ReconsiderPlayerSP( );
	void CheckLookTarget( );
	bool CheckEnemyStealth( idActor &target );
	bool NoticeEnemy( idActor &target, int delay );
	static int DecisionDelay( int minimum, int maximum );
	idEntity *NearestVisibleEnemy( bool actorsOnly = false, bool findPlayersFirst = false );
	idEntity *LeaderOpponent( bool actorsOnly = false ) const;
	idEntity *AlertOpponent( bool following );
	bool FollowingLeader( ) const;
	bool UsesDefaultBehavior( ) const;
	bool DefaultLeaderIdle( ) const;
	int FilterTactical( int availableTactical ) override;
	bool CheckForEnemy( bool useFov, bool force ) override;
	bool RangedChaseEnabled( ) const override;

	bool UsesAlternateFire( const char *attackName ) const;
	void SetAlternateFire( bool enabled );
	void SearchStart( int home );
	void SetBehaviorOrder( int order );
	bool RequestCoverFire( const jk2::squad_t &group, const idVec3 &muzzle, const char *attackName, idVec3 impact );
	bool InfantryShotAvailable( idActor &target );
	bool InInfantryFiringCone( ) const;
	idVec3 InfantryMuzzle( const char *attackName );
	void CheckScoutArrival( );
	bool CanAcceptSquadGoal( ) const;
	bool CanAimInfantryWeapon( ) const;
	bool ProtectedOpponent( const idEntity *target ) const;
	bool EnemyInSaberDuel( ) const;
	void BSEmplaced( );
	bool HasRifleShot( idActor &target, const idVec3 &muzzle, idEntity **obstruction = NULL, idVec3 *impact = NULL );

	bool GetAttachedMuzzle( const char *attackName, idVec3 &muzzle, idMat3 &axis, bool lastShot = false );
	idAnimatedEntity *CreateSaberHilts( );
	void UpdateWristHiltsJK3( );
	bool SetScriptBladeJK3( int index, bool active );
	void PresentScriptBladesJK3( );
	idAutoPtr<jkxSaberPresentation> scriptBlades[ 2 ];
	void PickupSaberSP( const idDict &item );
	bool GiveForceAmmoSP( int quantity, int count );
	void ClearPickupHilts( );
	void RemoveScriptOffhandJK3( );
	void ReleasePickupSaber( );
	void RemoveGunAttachments( );
	bool EnsureWeaponAttachment( const char *attackName );

private:
	static void ThrowKnockdown( idActor &caster, idActor &receiver, bool pull, bool strong );
	bool BeginFall( int fall, bool thrown );
	jkxWeaponPresentation weaponPresentation;
	void Event_Attack( const char *attackName, const char *jointName );
	void CancelScriptedShots( );
	void Event_ScriptedE11Shot( const char *jointName );
	void Event_CombatE11Shot( const char *jointName, int targetSpawnId );
	void Event_WeaponChargeFire( const char *attackName, const char *jointName, int targetSpawnId );
	bool WeaponPausedSP( );
	bool BeginWeaponCharge( const char *attackName, bool alternate );
	void ControlWeapon( const idAngles &angles, const usercmd_t &cmd );
	void Event_MeleeContact( const char *attackName );
	bool StartMeleeSP( const char *attackName, bool rifle );
	void CancelWeaponCharge( );
	bool StartFallbackMove( idEntity &goal, float minDist ) override;
	bool SetActorWidth( float halfWidth );
	bool ReachedGoal( const idEntity &goal ) const;
	bool NavGoalOverlapDestination( const idEntity &goal, idVec3 &destination, int &destinationArea ) const;
	bool DirectNavGoalDestination( const idEntity &goal, idVec3 &destination ) const;
	stateResult_t State_Torso_Surrender( const stateParms_t &parms );
	bool EquipBlaster( bool pistol = false );
	bool SetScriptWeaponSP( int order );
	void ReplaceLoadoutSP( jkx::weapon_t weapon );
	bool CanRecoverWeapon( ) const;
	bool EquipPickupWeapon( jkx::weapon_t weapon );
	void TouchDroppedWeapons( );
	int					  moverTouchFrame = -1;
	idStaticList<int, 32> moverTouches;
	bool marchHeld = false;
	stateResult_t State_Legs_MarchHold( const stateParms_t &parms );
	stateResult_t State_Torso_ForcedMarch( const stateParms_t &parms );
	bool CinematicOrder( ) const;
	bool CinematicDirectFire( ) const;
	void UpdateCinematicFire( );
	bool AdvanceFightOrder( ) const;
	void UpdateAdvanceFight( );
	void UpdateNavGoalCombat( ) override;
	void ReleaseGuardPose( );
	void EndSearch( const char *next );
	void ClearWaypointOrder( );
	void UpdateWaypointOrder( );
	bool CanFlyEdgeJK3( ) const;
	int SearchNode( int previous );
	int SearchNodeJK3( int previous, const idVec3 &feet );
	bool MoveToBranchJK3( int from, int to, const idVec3 &position, float radius );
	bool SearchPosition( int node, idVec3 &position ) const;
	int SearchNeighbor( int node, const idVec3 *danger = NULL );
	void UpdateWanderJK3( );
	bool FleeingJK3( ) const;
	bool UpdateFleeJK3( );
	bool CivilianDefaultJK3( );
	void PlayGuardPose( const char *clip );
	void UpdateJumpOrder( );
	void ClearJumpOrder( );
	void JumpClip( const char *clip, bool both );
	bool StartStaffAttack( const char *attackName, bool lunge );
	void StaffTrace( );
	bool UpdateStaffFall( );
	stateResult_t State_HeldPose( const stateParms_t &parms );
	void SetNoClipOrder( bool enabled );
	void CustomMove( ) override;
	void Event_CheckRemoval( );
	bool WaitingForOrder( ) const;
	bool PilotThrown( );
	bool PilotMasterUpdate( );
	void PilotUpdateEnemy( idEntity &opponent, rvVehicle &ride );
	void PilotSteerVehicle( rvVehicle &ride, idEntity &opponent );
	stateResult_t State_PilotApproach( const stateParms_t &parms );
	stateResult_t State_WaitOrder( const stateParms_t &parms );
	void Event_SetActor( const char *field, float value );
	void Event_LookTarget( const char *target );
	void Event_SetNamedEnemy( const char *target );
	void Event_FacingDone( );
	void Event_ViewTarget( const char *target );
	void Event_CaptureGoal( const char *target );
	void Event_WatchTarget( const char *target );
	void Event_SetNamedLeader( const char *target );
	void Event_ScepterBeam( );
	void Event_AnimFirePrimary( );
	void Event_AnimFireAlternate( );
	void AnimationMuzzleJK3SP( bool alternate );
	void Event_PlayBodyAnim( const char *clip );
	void Event_PlayUpperAnim( const char *clip );
	void Event_PlayLowerAnim( const char *clip );
	bool PlayLowerAnimation( const char *clip );
	bool PlayAnimation( const char *clip, bool upperOnly );
	void Event_HoldAnim( );
	void Event_HoldUpperAnim( );
	bool HoldAnimation( bool upperOnly );
	bool SetAnimHoldTime( bool torso, bool legs, int duration );
	void Event_StartNavGoal( const char *goalName );
	void Event_NavGoalStatus( const char *goalName );
};
