// Copyright (C) 2026 JKX
#pragma once
#include "../gamesys/Taunt.h"
#include "../gamesys/ShieldShell.h"
#include "BoltPrediction.h"
#include "BodyQueue.h"
#include "PlayerDefinition.h"
#include "ArenaSpecial.h"
#include "ArenaView.h"
#include "RelicPolicy.h"
#include "Recoil.h"
#include "ViewTint.h"
#include "../weapon/SaberMoveController.h"
#include "CommandRandom.h"
#include "ItemPrediction.h"
#include "hud/Match.h"
#include "PredictTrigger.h"
#include "../jk3mp/SiegeStats.h"
#include "Animation.h"
#include "Pose.h"
#include "MovementSpeed.h"
#include "DeathPose.h"
#include "LimbFlight.h"
#include "Pain.h"
#include "../jk3mp/Arm.h"
#include "../jk3mp/GenericCommand.h"
#include "../jk3mp/Jetpack.h"
#include "../jk3mp/Cloak.h"
#include "../jk3mp/Idle.h"
#include "../jk3mp/ScriptAnimation.h"
#include "../jk3mp/PowerDuel.h"
#include "ForcePowers.h"
#include "ForceEligibility.h"
#include "MindTrick.h"
#include "DrainNetwork.h"
#include "Enhancement.h"
#include "EnhancementNetwork.h"
#include "ForceDefense.h"
#include "Holdable.h"
#include "WeaponHand.h"
#include "Use.h"
#include "PlayerEvent.h"
#include "SaberStyle.h"
#include "FlightState.h"
#include "SaberActivation.h"
#include "../jk2mp/SaberContact.h"
#include "../jk3mp/SaberContact.h"
#include "../jk2mp/Scope.h"
#include "../jk2mp/Movement.h"

// Owner command state. No handles, entity pointers or presentation clocks.
namespace jkx {
struct arenaItemDef_t;
struct predictionState_t {
	rejectedInput_t	 rejected;
	saberFlight_t	 flight;
	saberStyle_t	 style;
	bool			 jumpHeld	  = false;
	jumpMove_t		 jumpMove	  = jumpMove_t::None;
	int				 jumpMoveTime = 0;
	bool			 jumpLegsOnly = false;
	disruptorScope_t scope;
	int	  life			  = 0;
	int	  forcePower	  = 100;
	int	  forceRegenTime  = 0;
	int	  jumpDrainTime	  = 0;
	float			 jumpCharge		 = 0.0f;
	int				 jumpAddTime	 = 0;
	float			 jumpStart		 = -24.0f; // Zero Raven origin, expressed as native feet.
	bool  jumping		  = false;
	bool  levitating	  = false;
	int	  speedUntil	  = 0;
	int	  speedCancelTime = 0;
	float			 speedScale		 = 1.0f;
	handExtend_t	 hand			 = handExtend_t::None;
	int				 throwReady		 = 0;
	int	  handUntil		  = 0;
	int	  lightningUntil  = 0;
	int				 drainUntil		 = 0;
	int				 drainReady		 = 0;
	int				 drainHandUntil	 = 0;
	int				 drainPass		 = 0;
	int	  lightningReady  = 0;
	int				 electrifyTime	 = 0;
	int	  gripUntil		  = 0;
	int	  gripReady		  = 0;
	int	  gripDamageTime  = 0;
	int				 grippedUntil	 = 0;
	bool			 lifted			 = false;
	int	  gripTarget	  = 0;
	unsigned int	 trickTargets	 = 0;
	int				 trickCancelTime = 0;
	jkx::enhancementMP_t enhancement;
	int				 seeingUntil	 = 0;
	int	  trickUntil	  = 0;
	int				 impulseSequence = 0;
	bool			 medpac			 = false;
	bool			 medpacBig		 = false;
	jetpack_t		 jetpack;
	cloak_t			 cloak;
	bool			 binoculars		 = false;
	bool			 usingBinoculars = false;
	bool			 sentry			 = false;
	bool			 sentryDeployed	 = false;

	void Write( idBitMsgDelta &msg ) const;
	void Read( const idBitMsgDelta &msg );
};
}

class jkxArenaEmplaced;
class jkxMount;
class jkxSiegeItem;
class jkxShieldLinesMP;
class jkxVisualDeath;

class jkxMultiplayerPlayer : public idPlayer {
public:
	idRenderModel *CarriedFlagModelMP( int powerup );
	bool BlockThrownSaber( const idVec3 &point );
	bool UsingEmplaced( ) const;
	void EmplacedSightMP( const renderView_t &view, idVec3 &start, idVec3 &direction ) const;
	bool OperatingGun( ) const;
	void DrawScreenTintsMP( bool thirdPerson );
	void EmplacedViewJK3MP( idAngles &angles ) const;
	bool CombatCameraMP( ) const;
	bool ActionCameraJK3MP( renderView_t &view, float range, bool continuing = false );
	bool CanBoardJK3MP( const jkxMount &mount ) const;
	jkxMount *CurrentMountJK3MP( ) const;
	void MountCommandJK3MP( jkxMount &mount, usercmd_t &cmd );
	bool RiderSeatJK3MP( ) const;
	bool ReplayRiderSaberJK3MP( );
	bool RiderHullJK3MP( idEntity *mount, idClipModel &body, const idVec3 &position );
	bool SpeederGunJK3MP( ) const;
	void LinkWeaponsJK3MP( );
	bool RiderWeaponJK3MP( jkxMount &mount, bool animal, const char *pose, const usercmd_t &input );

	int MountLifeMP( ) const {
		return predicted.life;
	}
	bool CrosshairRayJK3MP( const renderView_t &view, idVec3 &start, idVec3 &direction, const idEntity *&ignore ) const;
	void BatonShockMP( int duration );
	void DempShockJK3MP( );
	const char *EWebLegs( ) const;
	bool SuppressHandWeapon( );
	static bool OnSameTeam( const idPlayer &actor, const idPlayer &target );
	using idEntity::CanTakeDamage;
	bool CanTakeDamage( const idEntity *attacker, const idDict &damageDef ) const;
	void BreakSpawnProtection( );
	void SaberAttackEvent( jkx::saberMoveName_t previous, jkx::saberMoveName_t current );
	void RecordArmDamageJK3( jkx::hitLoc_t region, int damage );
	bool WriteInitialEnhancementMP( idBitMsg &msg ) const;
	int RageDamageMP( int damage, const idDict &def ) const;
	int DefendDamageMP( int damage, idEntity *attacker, idEntity *inflictor, const idDict &def );
	int RageFireTimeMP( int delay ) const;

	bool RageActiveMP( ) const {
		return predicted.enhancement.rageUntil > 0 && predicted.enhancement.rageUntil >= gameLocal.time;
	}
	bool WriteInitialDrainMP( idBitMsg &msg ) const;
	bool WriteInitialEquipmentMP( idBitMsg &msg ) const;
	bool WriteInitialArmJK3( idBitMsg &msg ) const;

	int BrokenLimbsJK3( ) const {
		return armInjury.Active( predicted.life, health > 0 && !spectating && !pfl.dead );
	}

	int BrokenLimbsAtJK3( int time ) const {
		return time >= armInjury.start ? BrokenLimbsJK3( ) : jkx::ARM_INTACT;
	}

	const char *ArmPainJK3( int &start ) const;
	CLASS_PROTOTYPE( jkxMultiplayerPlayer );
	~jkxMultiplayerPlayer( ) override;
	void Spawn( );
	void Restart( ) override;
	void SetupGameModelMP( bool forceReload, bool loadNow = false );
	static void LoadDeferredPlayers( );
	void ActualLoadDeferredPlayers( );
	static void LoadDeferredAfterAddBot( const char *name );
	static void SetSaberSession( int slot, const idEntity *previous );
	static void SaveFollowMP( int slot );
	static void PrepareFollowMP( int slot );
	static void RestoreFollowMP( int slot );
	static void ClearFollowMP( int slot );
	static void ResumeFollowMP( idPlayer &player );
	static void SaveDuelSession( int slot );
	static void RestoreDuelSession( int slot );
	void ScoreboardFrame( bool visible );
	jkx::scoreDisplayMP_t scoreDisplay;
	int				  duelLosses = 0;
	jkxBoltPrediction predictedBolts;
	jkx::recoilReplay_t viewRecoil;
	void ConcussionImpulseJK3MP( );
	void DiscardSaberAttackMP( int command );
	void Present( ) override;
	void SpawnToPoint( const idVec3 &origin, const idAngles &angles ) override;
	bool ApplySpawnVitalsMP( );
	void SetHolocronsMP( int mask, int acquired = -1 );

	jkx::holocronTouchMP_t &HolocronTouchMP( ) {
		return holocronTouch;
	}

	int HolocronsMP( ) const {
		return holocronBits;
	}

	bool TakeMasterSaberMP( );
	void ReleaseMasterSaberMP( bool death );
	void UpdateMasterMusicMP( );

	bool IsJediMasterMP( ) const {
		return isJediMaster;
	}
	bool ForceUserInfoChangedMP( idDict &info );
	void MaintainBodyQueue( );
	bool BodyOwnerRaggingJK3MP( int instance, int model, int pose, int copy, int ownerSpawn, int ownerLife,
								idList<idJointMat> &sample, const char *&reference ) const;
	void ClearSiegeClass( );
	jkxSiegeItem *HoldingObjectiveJK3MP( ) const;
	void SetObjectiveJK3MP( jkxSiegeItem *item );
	void UpdateSiegeStatsJK3MP( );
	static void ReadSiegeStatsJK3MP( const idBitMsg &msg );
	bool SiegeBarsJK3MP( const jkxMultiplayerPlayer &target, float &healthWidth, float &ammoWidth ) const;
	void ReleaseDetPacks( bool switchingSides );
	void PresentBodyDie( );
	void SendDisintegration( const idVec3 &point );
	bool WriteInitialBodyDie( idBitMsg &msg ) const;
	bool WriteInitialDisintegrationMP( idBitMsg &msg ) const;
	void RecordPainMP( int damage, int armorSave, const char *damageDefName, const idVec3 &direction );
	void DamageFeedbackMP( );
	void UpdateAttackerMP( );
	void WriteHackingJK3MP( idBitMsgDelta &msg ) const;
	void ReadHackingJK3MP( const idBitMsgDelta &msg );
	bool HackingIntervalJK3MP( int &until, int &duration ) const;
	void QueueRateDelayMP( int sequence ) const;

	int LastAttackerMP( int viewId ) const {
		return viewId == attackerViewMP ? attackerIdMP : -1;
	}

	int PainDebounceMP( ) const {
		return damageFeedback.debounce;
	}

	void SuppressPainMP( int until ) {
		damageFeedback.debounce = until;
	}
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void SaberClash( const idVec3 &point );
	void SaberHitMP( idEntity &victim, const idVec3 &point, const idVec3 &normal, int amount, bool thrown = false );
	void CompensateSaberHitMP( int bladeIndex, const idVec3 &start, const idVec3 &end );
	void StartFallingToDeath( );
	void Event_FallingToDeath( );
	void RememberPusher( idEntity *attacker );
	idActor *RecentPusherMP( bool crew = false ) const;
	idEntity *HazardKillerJK3MP( idEntity *attacker, const char *damageDefName ) const;
	void ThinkMatchPaused( int deltaMsec ) override;
	bool FallingToDeath( ) const;
	float FallFade( ) const;
	void FallView( renderView_t &view ) const;
	void SpaceTouch( idEntity &volume );
	int impactSoundDebounceTime = 0;
	int radarLockSoundDebounceTime = 0;
	void DuelTeamCommand( const idCmdArgs &args );
	void CheckForceTeamJK3MP( );
	void TeamCommandMP( int request );
	bool AllowKillCommandMP( ) const;
	void PrivateDuelCommand( );
	bool WriteInitialDuelMP( idBitMsg &msg ) const;
	bool ServerReceiveEvent( int event, int time, const idBitMsg &msg ) override;
	void ShieldHitMP( const idVec3 &direction, int absorbed );
	bool ClientReceiveEvent( int event, int time, const idBitMsg &msg ) override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;
	bool DoSlowFall( );
	int KnockDown( int duration = 1100 );
	bool SetGrapplePoseMP( const char *clip, int extraTime );
	void ShortenGrappleMP( int remaining );
	const char *GrapplePoseMP( ) const;
	bool GrappleHoldMP( int &start );
	bool GrappleChannelsMP( );
	int GrappleUntilMP( ) const;
	bool WriteInitialGrappleMP( idBitMsg &msg ) const;
	bool TryMeleeSpecialMP( );

	bool KnockedDown( ) const {
		return jkx::KnockedDown( predicted.hand );
	}

	bool WeaponHandActive( ) const;
	bool JediDodgeEvasionMP( const idVec3 &point );
	const char *DodgePoseMP( ) const;
	bool DodgingMP( ) const;
	bool PauseWeaponHand( jkx::weaponSwitch_t &change );
	void ItemButtonEventMP( int impulse );

	void TapItemMP( ) {
		itemTap = true;
	}

	bool RespawnItemHeldMP( ) const {
		return respawnItemHeld;
	}

	void SetRespawnItemHeldMP( bool down ) {
		respawnItemHeld = down;
	}

	bool HasRespawnPoseMP( ) const {
		return DeathAnimation( SelectedDeathPose( ) ? SelectedDeathPose( ) : 1 ) != 0;
	}

	bool WriteInitialIdlePoseJK3( idBitMsg &msg );
	bool WriteInitialScriptAnimationJK3MP( idBitMsg &msg );
	void SendScriptAnimationJK3MP( );
	void UpdateScriptAnimationJK3MP( );
	bool WriteInitialDeathPose( idBitMsg &msg );
	void SeverLimbMP( jkx::hitLoc_t region, const idVec3 &point, const idVec3 &direction );
	bool WriteInitialLimbMP( idBitMsg &msg ) const;
	static void SendInstanceStateMP( idPlayer &viewer );
	static void ClearInstanceLimbsJK2MP( idEventQueue &queue );

	int LimbSeedMP( ) const {
		return ( entityNumber << 8 ) ^ predicted.life;
	}
	bool WriteInitialLookJK3( idBitMsg &msg );
	bool CorrectMotionMP( );
	void ResetBodyPoseMP( );
	void ApplyBodyPoseMP( bool aim, const idAngles &correction, float legTurn, int direction );
	bool WriteInitialSpeedJumpJK2( idBitMsg &msg );
	bool KeepSpeedJumpTorso( const char *clip );
	const char *CheckClientIdleJK3( const char *legs, bool busy, bool melee, int &start );
	void RequestTaunt( jkx::taunt_t taunt );
	bool FullBodyTaunt( const char *clip );
	bool UseButtonReadyJK3MP( );
	bool UseTriggerJK3MP( idEntity &trigger, int duration );
	void HoldUseButtonJK3MP( bool repair = false, bool dispensing = false );
	const char *ForceHandPose( ) const;
	bool GetupPushJK3MP( ) const;
	const char *JumpPose( int &start, bool &legsOnly );

	const jkx::weaponLandingMP_t &WeaponLanding( ) const {
		return weaponLanding;
	}
	bool StuckToWall( ) const;

	bool RestartJump( int previousStart, int previousEnd ) const {
		return jkx::RestartJumpMP( jumpPose.start, previousStart, previousEnd, jumpPose.move,
								   GetGameTitle( ) == jkx::GAME_JK3 );
	}
	bool CanSaberJump( ) const;
	bool ForceSaberSpecialMP( ) const;
	void SaberAnglesMP( const idAngles &previous );
	const char *SelectSaberSpecialMP( int style, bool pairedJump, bool attack, idVec3 &velocity );
	jkx::saberMoveName_t CartwheelAttackJK3MP( int style );
	void LaunchSaberAttack( jkx::saberMoveName_t move, const idVec3 &velocity );
	void CheckGroundJump( idPhysics_Player &physics, const idVec3 &origin, const usercmd_t &cmd );
	bool PushOffMP( idPhysics_Player &physics, usercmd_t &cmd, bool grounded, bool held );
	void BeginMove( idPhysics_Player &physics, usercmd_t &cmd );
	void JumpCueMP( int commandTime );
	void StopOnSlopeReturn( idPhysics_Player &physics, bool returning );
	bool ClientStale( ) override;
	void ClientPredictionThink( ) override;
	void PredictTriggerTouchesMP( );

	bool HyperspaceMP( ) const {
		return triggerPrediction.hyperspace;
	}

	void EndMove( idPhysics_Player &physics, const idVec3 &origin, const usercmd_t &cmd, int &fallSeverity );

	bool MustKeepSaberJK2MP( ) const;
	bool RolledOnLanding( ) const {
		return !stepSupported && predicted.jumpMoveTime == gameLocal.time && jkx::InRollMP( predicted.jumpMove );
	}

	bool ConsumeImpulse( ) {
		return jkx::ConsumeImpulseEdge( gameLocal.isNewFrame, ( usercmd.flags & UCF_IMPULSE_SEQUENCE ) != 0,
										lastImpulseBit );
	}
	void PredictImpulse( int impulse );
	void ForceTeamPower( bool heal, bool selected = false );
	bool AcknowledgeSaberSelection( );
	void ToggleSaberMP( );
	void ScriptSaberJK3MP( bool active );

	unsigned &SaberCommandSeedMP( ) const {
		return commandRandom.Seed( usercmd.gameTime );
	}
	jkx::saberMoveName_t SaberAttackForMovementMP( int style, jkx::saberMoveName_t current,
												   jkx::saberMoveName_t requested = jkx::LS_NONE );

	void PredictBladeState( ) {
		bladeCommandTime = gameLocal.time;
	}

	bool WeaponHandBusyMP( ) const {
		return predicted.hand != jkx::handExtend_t::None || predicted.gripUntil || predicted.lightningUntil ||
			   predicted.drainUntil;
	}

	bool CanLockSaber( ) const {
		if ( jumpPose.Active( gameLocal.time ) &&
			 ( jkx::InRollMP( jumpPose.move ) ||
			   jkx::SpecialJumpMP( jumpPose.move, GetGameTitle( ) == jkx::GAME_JK3 ) ) ) {
			return false;
		}
		return !predicted.flight.rank && !WeaponHandBusyMP( ) && !IsCrouching( );
	}

	jkx::saberMoveName_t SaberBlockMove( const idVec3 &point, int strength, bool thrown, bool missile = false );
	bool BlockDisruptor( const idVec3 &point );
	bool BlockDeadSaber( const idVec3 &point, idVec3 &delta );
	idAI::saberBoltContact_t BlockMissileMP( idEntity *shooter, const trace_t &impact, const idVec3 &incoming,
											 idVec3 &outgoing, float &boltSpeed );

	void InvalidateReplayBlade( ) {
		replayTime = -1;
	}

	int ScaleSaberTraceMP( int raw, int bladeIndex ) const;

	float SaberTraceDamage( jkx::saberMoveName_t move, int style, int start, int end, int power, const idVec3 &base,
							const idVec3 &tip, const idVec3 &previousBase, const idVec3 &previousTip, int bladeIndex,
							bool superBreak = false ) {
		const bool	academy	   = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
		bool		transition = false;
		const float scale	   = academy ? TraceProfileJK3( move, bladeIndex, transition ) : 1.0f;
		const float damage =
			academy ? SaberTraceJK3( move, style, gameLocal.time, start, end, power, scale, transition, superBreak )
					: jkx::MasterBladeDamageMP(
						  jkx::SaberTraceDamage( move, style, gameLocal.time, saberAttackWound, saberIdleWound ), false,
						  IsJediMasterMP( ) );
		if ( gameLocal.isClient && IsLocalClient( ) ) {
			if ( pendingTraces.Num( ) == pendingTraces.Max( ) ) {
				pendingTraces.RemoveIndex( 0 );
			}
			const bladeCommand_t command = { { gameLocal.time, move, style, jkx::saberContact_t::MISS },
											 base,
											 tip,
											 previousBase,
											 previousTip,
											 start,
											 end,
											 power,
											 damage > ( GetGameTitle( ) == jkx::GAME_JK3 ? 1 : 5 ) &&
												 !( usercmd.buttons & BUTTON_ATTACK ),
											 int( damage ),
											 scale,
											 transition,
											 superBreak,
											 SaberCommandTimeMP( ),
											 bladeIndex };
			pendingTraces.Append( command );
		}
		return damage;
	}

	void RecordSaberWound( jkx::saberContact_t contact, int damage, int style, float bodyFraction = 1.0f ) {
		if ( gameLocal.isClient && pendingTraces.Num( ) ) {
			bladeCommand_t &command = pendingTraces[ pendingTraces.Num( ) - 1 ];
			command.contact			= contact;
			command.bodyFraction	= bodyFraction;
		}
		if ( jkx::SaberRecoil( contact, damage, style ) ) {
			saberBlockTime = jkx::SaberBlockUntil( gameLocal.time, ForceRank( "saber_defense" ) );
		}
		if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
			jkx::RecordSaberWoundJK3MP( gameLocal.time, contact, saberIdleWound, saberAttackWound );
		} else {
			saberAttackWound = jkx::SaberWoundUntil( gameLocal.time, contact != jkx::saberContact_t::HIT );
		}
	}

	bool AcceptSaberClash( int damage, int style ) {
		if ( !jkx::SaberClashWound( jkx::saberContact_t::CLASH, damage, style, ForceRank( "saber_defense" ) ) ) {
			return false;
		}
		if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
			jkx::RecordSaberWoundJK3MP( gameLocal.time, jkx::saberContact_t::CLASH, saberIdleWound, saberAttackWound );
		} else {
			saberAttackWound = jkx::SaberWoundUntil( gameLocal.time, true );
		}
		return true;
	}

	jkx::saberMoveName_t SaberBlockQuadrant( const idVec3 &point ) const;
	bool KnockSaberOutJK3MP( const idVec3 &base, const idVec3 &velocity, bool duelLoss = false );
	bool SmashThrownSaberJK3MP( idActor &attacker, int damage, bool extraDefense );
	bool SpinningHiltMP( );
	void RecordSaberGuard( int move ) {
		guardTime = gameLocal.time;
		guardMove = move;
	}

	bool ForceSpeedActive( int now ) const {
		return jkx::SpeedActive( now, predicted.speedUntil );
	}

	int SaberStyle( ) const {
		return predicted.style.saberAnimLevel;
	}

	bool HasForcePowersJK3MP( ) const;
	int SaberDrawStyle( ) const {
		return predicted.style.DrawLevel( );
	}

	bool HasThrownSaberJK3MP( ) const {
		return jkx::HasThrownSaberJK3MP( predicted.flight.rank != 0, retrieveAfter );
	}

	const jkx::saberFlight_t &SaberFlight( ) const {
		return predicted.flight;
	}

	const jkx::predictionState_t &ForceGlowStateMP( ) const {
		return predicted;
	}

	bool AbsorbFlashMP( ) const {
		return absorbFlashUntil > gameLocal.time;
	}

	int ForceGlowTimeMP( ) const {
		return GestureTime( );
	}

	void InterruptSaberThrow( bool disconnected, bool spectator );

	bool ScopeActive( ) const {
		return predicted.scope.active;
	}

	bool ScopeLocked( ) const {
		return predicted.scope.locked;
	}

	bool ScopeZoom( usercmd_t &cmd, bool enabled, idInterpolate<float> &viewFov );
	bool HoldCharge( int start );
	bool PickupMedPack( );
	bool PickupBinoculars( );
	bool PickupSentry( );

	bool HasPortableShield( ) const {
		return portableShield;
	}

	bool SeekerActive( ) const {
		return jkx::SeekerActiveMP( gameLocal.time, droneUntil );
	}

	bool HasSeeker( ) const {
		return seeker;
	}

	void SentryRemoved( idEntity *sentry );
	void SendSentryExplosion( idEntity *sentry );
	bool CanSelectArenaWeapon( int slot ) const;
	int CycleArenaWeapon( int selected, bool next ) const;
	int ArenaExplosive( int current, int requested, bool wrapped = false ) const;
	int RetailArenaWeapon( int current, int number, bool clean ) const;
	int WeaponReserve( int slot ) const;
	int ForceAmmoMP( ) const;
	static int ArenaItemSlot( const idStr &item, bool academy = false );

	int DangerTimeMP( ) const {
		return Max( dangerTime, lastWeaponFireTime );
	}
	const jkx::predictionState_t &BotState( ) const {
		return predicted;
	}

	bool HasForceBoon( ) const {
		return jkx::TimedPowerupActiveMP( gameLocal.time, boonUntil );
	}

	int TimedPowerupEndMP( int index ) const {
		// In the same order as the four timers in the arena pickup and death paths.
		const int timers[] = { lightUntil, darkUntil, boonUntil, ysalamiriUntil };
		return index >= 0 && index < 4 ? timers[ index ] : 0;
	}

	bool HasYsalamiri( ) const;

	// A CTY flag suppresses Force powers but does not occupy PW_YSALAMIRI.
	bool HasTimedYsalamiriMP( ) const {
		return jkx::TimedPowerupActiveMP( gameLocal.time, ysalamiriUntil );
	}

	bool HasEnlightenment( bool dark ) const {
		return jkx::TimedPowerupActiveMP( gameLocal.time, dark ? darkUntil : lightUntil );
	}

	int ForceRank( const char *key ) const;
	bool ForcePowerUsableOn( jkxMultiplayerPlayer &target, int power ) const;
	void PresentSightMP( idPlayer &viewPlayer );
	void ReceiveThrowJK3MP( idActor &caster, int rank, bool pull );
	int ReceiveDrainJK3MP( int rank );
	void ReceiveLightningJK3MP( idActor &caster, int rank );
	int ReceiveGripJK3MP( idActor &caster, int rank );

	bool GripCrippledJK3MP( ) const {
		return GetGameTitle( ) == jkx::GAME_JK3 && predicted.grippedUntil > gameLocal.time;
	}

	const jkx::jetpack_t &Jetpack( ) const {
		return predicted.jetpack;
	}

	bool Cloaked( ) const {
		return predicted.cloak.active;
	}

	void ApplyCloakJK3MP( bool active, bool sound );
	void UpdateCloakJK3MP( );
	void DempDecloakJK3MP( );
	bool PickupArenaItem( const idDict &args );
	bool PredictPickupMP( idItem &item );
	bool PresentedPickupMP( const idItem &item ) const;
	void PresentPickupMP( const idDict &args );
	float PickupScaleMP( ) const;

	void ClearPickupMP( ) {
		pickupIndexMP = 0;
	}

	void DrawPickupMP( ) const;
	bool PickupDroppedWeapon( const idDict &args );
	void TossClientItems( );
	void ReturnCarriedFlag( bool suicide, bool noDrop );
	void RemovePowerups( );
	void AdjustClientSpeed( float &speed, float &crouchSpeed );
	void ResetSpeedSmashJK2MP( const idVec3 &velocity );
	void RecordHeldSpeed( jkx::saberMoveName_t move, int style, int start, int end, bool both );

	bool AcceptAmmoSnapshot( ) const {
		return !IsLocalClient( ) || processedCommandTime >= inventory.ammoPredictTime;
	}

	bool HasDetPackPlanted( ) const {
		return hasDetPackPlanted;
	}

	void PredictDetPack( bool planted ) {
		hasDetPackPlanted  = planted;
		detPackCommandTime = gameLocal.time;
	}

	void UpdateMindTrickVisibility( renderEntity_t *weaponRender, renderEntity_t *headRender = NULL );

	bool MindTrickHidden( ) const {
		return wasHidden;
	}

	jkx::duelTeam_t DuelRoleMP( ) const {
		return replicatedDuelTeam;
	}

private:
	friend class jkxArenaEmplaced;
	idEntityPtr<jkxSiegeItem> holdingObjectiveItem;
	bool					  snapshotForceLimit = false;
	bool ForceLimitedJK3MP( ) const;
	void ReleaseObjectiveJK3MP( bool death );
	void PresentCloakJK3MP( idPlayer &viewer, renderEntity_t *weaponRender, renderEntity_t *headRender );
	const idDeclSkin	 *cloakSkin			 = NULL;
	const idDeclSkin	 *cloakPrevious[ 3 ] = { };
	idEntityPtr<idActor>  otherKiller;
	int					  otherKillerTime		  = 0;
	int					  otherKillerDebounceTime = 0;
	int					  fallLife				  = 0;
	jkx::playerEventMP_t  fallEvent;
	jkx::playerEventMP_t  spaceEvent;
	jkx::playerEventMP_t  itemFailureEvent;
	jkx::jumpHistoryMP_t  acceptedJumps;
	jkx::jumpListenerMP_t jumpListener;
	int					  fallTime				  = 0;
	idVec3				  fallOrigin			  = vec3_origin;
	idEntityPtr<idEntity> spaceVolume;
	int					  spaceLife		   = 0;
	int					  spaceSuffocation = 0;
	bool				  spaceGravity	   = false;
	idVec3				  previousGravity  = vec3_origin;
	void UpdateSpace( idPhysics_Player &physics );
	void ClearSpace( );
	void SendHazard( int state );
	friend class jkxEWeb;
	int					   nextSiegeStats	   = 0;
	int					   siegeSnapshotWeapon = -1;
	jkx::siegeStatsJK3MP_t siegeStats[ MAX_CLIENTS ];
	static jkxMultiplayerPlayer *SiegeStatsPlayerJK3MP( int spawn, int life );
	int SiegeWeaponJK3MP( ) const;
	void ResetSiegeStatsJK3MP( );
	bool SiegeStatViewerJK3MP( ) const;
	bool SiegeStatPeerJK3MP( const jkxMultiplayerPlayer &target ) const;
	int SiegeAmmoMaximumJK3MP( ) const;
	void LostEWeb( );
	bool						  gunHidWeapon = false;
	idEntityPtr<jkxArenaEmplaced> emplaced;
	jkx::viewTint_t				  screenTints;
	int							  tintLife			 = -1;
	int							  actionCameraTime	 = -1;
	int							  actionCameraLife	 = 0;
	idVec3						  actionCameraOrigin = vec3_origin;
	int							  emplacedTime = 0;
	void EmplacedCommand( idPhysics_Player &physics, usercmd_t &cmd );
	void LeaveEmplaced( );
	int useDelay = 0;
	idEntityPtr<idEntity> hackingTarget;
	idAngles			  hackingAngles = ang_zero;
	jkx::hackIntervalJK3MP_t hacking;
	void StopHackingJK3MP( );
	void UpdateHackingJK3MP( bool use );
	jkx::buttonHoldJK3MP_t buttonHold;
	jkx::buttonHoldJK3MP_t repairHold;
	bool				   hasDispenser		 = false;
	bool				   hasHealthDispenser	= false;
	bool				   hasAmmoDispenser		= false;
	int					   tossableItemDebounce = 0;
	int					   ammoTimerLife		= 0;
	void TossAmmoJK3MP( );
	int					   medSupplyDebounce = 0;
	int					   isMedHealed		 = 0;
	int					   isMedSupplied	 = 0;
	int					   medLoop			 = 0;
	void UpdateDispenserSoundJK3MP( );
	int					   buttonSent	   = 0;
	int					   buttonSentUntil = 0;
	void SendButtonHoldJK3MP( bool repair = false );
	bool UseDispenserOnJK3MP( jkxMultiplayerPlayer &target );
	void TryUse( const usercmd_t &cmd );

	jkx::triggerPredictionMP_t triggerPrediction;
	// Remote appearance is client presentation, never part of a replay or snapshot.
	bool			deferredModel	   = false;
	bool			queuedModel		   = false;
	int				modelTeam		   = TEAM_NONE;
	int				requestedModelTeam = TEAM_NONE;
	idStr			forcedModelRequest;
	idStr			modelVoiceDef;
	jkx::deferredLoadMP_t deferredLoad;
	jkx::duelTeam_t replicatedDuelTeam	  = jkx::duelTeam_t::UNASSIGNED;
	friend class jkxHudState;
	bool				   hasDetPackPlanted  = false;
	int					   detPackCommandTime = 0;
	jkx::predictionState_t predicted;
	idStr				   activeForceJK2;
	idStr				   lastForceRequest;
	bool				   forceButtonNeedRelease = false;
	void PublishForceLoadoutJK2( );
	int	 holocronBits	  = 0;
	jkx::holocronTouchMP_t holocronTouch;
	int	 acquiredHolocron = -1;
	void MasterCueMP( bool taking );
	jkx::masterMusicMP_t masterMusic;
	bool isJediMaster	  = false;
	void ApplySpecialForceMP( );
	void SelectHolocronMP( int power );
	bool RestoreForceLoadoutJK2( const idDict &info );
	int saberSpecialCost = 0;
	jkx::saberMoveName_t SaberKickMP( bool melee, bool returning ) const;
	jkx::saberMoveName_t SaberKataMP( int style ) const;
	float GroundDistanceMP( ) const;
	bool StabDownTargetMP( );
	int	 grappleForward	 = 0;
	bool predictedKickMP = false;
	int	 grapplePose	 = 0;
	int	 grappleUntil	 = 0;
	int	 grappleLife	 = 0;
	int	 grappleStart	 = 0;
	bool grappleSubmitted = false;
	bool riderHull		  = false;
	int	 riderContents	  = 0;
	int	 riderSolidUntil  = 0;
	void SendGrappleMP( );
	bool				   rejectedJump = false;
	bool				   rejectedShot = false;
	void RejectFirstInput( const usercmd_t &cmd );
	int					   weaponChargeSubtractTime = 0;
	int					   bladeCommandTime			= 0;
	int					   bladeImpulseSequence		= 0;
	int					   loggedSaberStyle			= 0;
	int					   gestureSnapshotTime		= 0;
	int					   gestureReceivedTime		= 0;
	int								  gripMoveTime			   = 0;
	int								  gripSoundTime			   = 0;
	int								  gripStarted			   = 0;
	bool							  gripSqueezed			   = false;
	idEntityPtr<idActor>			  gripOwner;
	int					   processedCommandTime		= 0;

	// Weapon presentation only runs once. Keep charge admission for the
	// same command when the local client replays it after releasing fire.
	struct scopeCharge_t {
		int life  = 0;
		int frame = -1;
		int arena = -1;
	};

	scopeCharge_t scopeCharges[ 256 ];
	bool		  scopeSlow = false;

	struct impulse_t {
		int	 life	  = 0;
		int	 frame	  = -1;
		int	 arena	  = -1;
		int	 value	  = 0;
		int	 sequence = 0;
		bool admitted = false;
	};

	jkx::genericCommandJK3MP_t genericCommand;
	jkx::weaponHandMP_t		   weaponHand;
	bool AdmitGenericCommand( int command );
	bool	  lastImpulseBit = false;
	impulse_t impulses[ 256 ];
	int		  localSequence = 0;
	int		  nextGestureRequest = 0;
	void ForceKickFlip( jkxMultiplayerPlayer &target, const idVec3 &velocity );
	// Server-only contact between CheckJump and EndMove. Never replay victim effects.
	idEntityPtr<jkxMultiplayerPlayer> forceKickFlip;
	void AdjustAngleForWallRun( idPhysics_Player &physics, usercmd_t &cmd, bool pressed );
	void StartJumpMove( jkx::jumpMove_t move );
	bool UpdateWallJK3MP( idPhysics_Player &physics, usercmd_t &cmd, bool pressed );
	void WallEventJK3MP( int commandTime );
	int JumpLegDuration( int nominal ) const;
	jkx::speedJumpJK2MP_t speedJump;
	jkx::speedJumpJK2MP_t previousSpeedJump;
	jkx::speedJumpJK2MP_t localSpeedJump;
	jkx::jumpPoseMP_t jumpPose;
	jkx::weaponLandingMP_t weaponLanding;
	// Authoritative liquid contacts have their own cadence. Q4's camera
	// bob resets while zoomed or airborne and has user-adjustable rates.
	int stepCycle = 0;
	jkx::movementDirHistory_t directionHistory;

	// Replay uses the original pre-duck gait, never a later presentation frame.
	struct rollGait_t {
		int					 commandTime	= -1;
		int					 launchTime		= -1;
		int					 launchCost		= 0;
		idVec3				 launchVelocity = vec3_origin;
		jkx::saberMoveName_t launchMove		= jkx::LS_NONE;
		jkx::itemPressMP_t	itemPress;
		int					forceSelection = -1;
		int					 arena			= -1;
		bool				needRelease	   = false;
		float				jumpCharge	   = 0.0f;
		int					jumpAddTime	   = 0;
		int	 life	  = 0;
		int	 frame	  = -1;
		bool				forwardAir = false;
		bool				directFlip	 = false;
		bool				jumpBlocked	 = false;
		bool				allowRebound = false;
		bool				slopeStop	 = false;
		bool running  = false;
		bool rolling  = false;
		bool busy	  = false;
		bool starting = false;
		bool paired	  = false;
		int	 soulCal  = 0;
		jkx::saberSpeedMP_t saber;
	};

	rollGait_t rollGaits[ 256 ];
	bool OwnsCommandMP( const rollGait_t &sample, int frame ) const;
	jkx::saberSpeedMP_t snapshotSaberSpeed;
	bool UpdateRoll( jkx::speedMP_t &movement );
	bool TryRoll( const idPhysics_Player &physics, const usercmd_t &cmd, float delta );
	float LandingDelta( const idPhysics_Player &physics, const idVec3 &origin ) const;
	// Scratch between BeginMove and EndMove on authority and local prediction.
	mutable jkx::commandRandomMP_t commandRandom;
	bool		 chargedLaunch = false;
	bool						   jumpSoundTracked = false;
	bool		 stepSupported = false;
	float		 stepVelocity  = 0.0f;
	waterLevel_t stepWater	   = WATERLEVEL_NONE;
	void CrashLandStep( const idPhysics_Player &physics, float delta );
	int CrashLandEventMP( const idPhysics_Player &physics, float delta, bool rolled );
	bool landingDamage = false;
	// Client presentation only. Compatible model swaps retain the underlying track.
	const idMD5Anim *stepMotion = NULL;
	int				 stepStart	= 0;
	int				 stepFrame	= 0;
	int				 stepTime	= 0;
	void RecoverFootstep( );
	bool SaberBusy( ) const;
	void PlayMissileParry( jkx::saberMoveName_t parry );
	idAI::saberBoltContact_t MissileDefenseMP( const idVec3 &point, bool blade, idEntity *shooter,
											   const idVec3 &incoming, idVec3 &outgoing, float &boltSpeed );
	void UseMedPack( bool large = false );
	void UseSentry( );
	idEntityPtr<idEntity> deployedSentry;
	void UseBinoculars( );
	void PresentBinoculars( idInterpolate<float> &viewFov );
	void ApplyImpulseCommand( int impulse );
	void ApplyForceImpulse( int impulse );
	int	 teamPowerReady[ 2 ] = { };
	int	 teamPowerHandle	 = -1;
	int	 teamPowerUntil		 = 0;
	bool teamPowerHeal		 = false;
	int	 absorbFlashUntil	 = 0;
	void SendTeamPowerMP( bool heal, unsigned int recipients, bool absorb = false );
	void ReceiveTeamPowerMP( const idBitMsg &msg );
	void PresentTeamPowerMP( );
	void ClearTeamPowerMP( );
	idList<qhandle_t> sightHandles;
	jkxShieldLinesMP *shieldLines = NULL;
	void RunSaberThrow( const usercmd_t &cmd );
	void ReleaseDownedSaber( );
	idEntityPtr<idEntity> downedSaber;
	int					  retrieveAfter = 0;
	void CheckThrownSaberDamage( int touched, float distance );
	bool DeflectHiltJK3MP( idActor &defender );

	struct bladeCommand_t : jkx::saberTraceCommand_t {
		idVec3 base;
		idVec3 tip;
		idVec3 previousBase;
		idVec3 previousTip;
		int	   strikeStart;
		int	   strikeEnd;
		int	   power;
		bool   releasedCut;
		int	   replayDamage = 0;
		float  profileScale = 1.0f;
		bool   transition	= false;
		bool   superBreak	= false;
		int	   attackCommand = -1;
		int	   bladeIndex	 = 0;
		float  bodyFraction = 1.0f;
	};

	float TraceProfileJK3( jkx::saberMoveName_t move, int index, bool &transition ) const;
	float SaberTraceJK3( jkx::saberMoveName_t move, int style, int time, int start, int end, int power, float scale,
						 bool transition, bool superBreak ) const;
	int concussionCommand = -1;
	int SaberCommandTimeMP( ) const;
	void ReplaySaberWounds( );
	int snapshotIdleWound	= 0;
	int snapshotAttackWound = 0;
	int snapshotBlockTime	= 0;
	void ReplayBladeContact( jkxMultiplayerPlayer &remote );
	int										   replayTime = -1;
	int										   replayMask  = 0;
	int										   replaySwept = 0;
	jkxSaberMoveController::replayBlade_t	   replayBlades[ 16 ];
	void SampleReplayBladesMP( );
	idStaticList<bladeCommand_t, 64>		   pendingTraces;
	int										   saberIdleWound = 0;

	enum {
		EVENT_SABER_CLASH = idPlayer::EVENT_MAXEVENTS,
		EVENT_SENTRY_EXPLOSION,
		EVENT_DUEL_TEAM,
		EVENT_DEATH_POSE,
		EVENT_LOAD_DEFERRED,
		EVENT_DUEL_TAUNT,
		EVENT_IDLE_POSE,
		EVENT_SPEED_JUMP,
		EVENT_LOOK_TARGET,
		EVENT_INITIAL_DEATH_POSE,
		EVENT_ARM_INJURY,
		EVENT_PAIN_MP,
		EVENT_SEVER_LIMB,
		EVENT_BODY_DIE,
		EVENT_BUTTON_HOLD,
		EVENT_HAZARD,
		EVENT_REPAIR_HOLD,
		EVENT_AMMO_TIMER,
		EVENT_INITIAL_LIMB_JK2,
		EVENT_EQUIPMENT,
		EVENT_DRAIN,
		EVENT_ENHANCEMENT,
		EVENT_TEAM_POWER,
		EVENT_ITEM_FAILURE,
		EVENT_PRIVATE_DUEL,
		EVENT_GRAPPLE,
		EVENT_SABER_HIT,
		EVENT_SCRIPT_ANIMATION,
		EVENT_ARENA_TEAM,
		EVENT_SHIELD_HIT,
		EVENT_DISINTEGRATE,
		EVENT_VIEW_DAMAGE,
		EVENT_VIEW_ATTACKER,
		EVENT_SNAPSHOT_RATE_DELAY
	};

	bool attackerSeenMP = false;
	int	 attackerViewMP = -1;
	int	 attackerIdMP	= -1;

	jkx::scriptPoseJK3MP_t scriptPose = { };
	bool WriteScriptAnimationJK3MP( idBitMsg &msg, bool initial );

	jkx::localSoundsMP_t	localSounds;
	jkx::damageFeedbackMP_t damageFeedback;
	void SendViewDamageMP( int count, int type );
	int						damageYawMP	  = 255;
	int						damagePitchMP = 255;
	jkx::painEventMP_t		painEvent;
	int						localHealthLoss = 0;
	bool UsesLocalPainMP( ) const;
	void PainEventMP( int remaining );
	void SendPainEventMP( int remaining );

	jkx::lookTargetJK3MP_t lookTarget;
	jkx::armDamageJK3MP_t  armDamage;
	jkx::armInjuryJK3MP_t  armInjury;
	int					   lookTime	 = 0;
	int					   poseLife	 = 0;
	int					   poseFrame = -1;
	idAngles			   lastHeadAngles{ 0, 0, 0 };
	jkx::torsoPitchJK2MP_t torsoPitch;
	idActor *FindLookTargetJK3( );
	idActor *LookTargetJK3( ) const;
	void UpdateLookTargetJK3( bool aim );
	void WriteLookTargetJK3( idBitMsg &msg ) const;

	jkx::idlePoseJK3MP_t idlePose;
	idAngles			 idleViewAngles{ 0, 0, 0 };
	int					 idleTime	= 0;
	int					 idleHealth = 0;
	void SendIdlePoseJK3( int pose );

	jkx::deathPose_t deathPose;
	jkx::limbEventMP_t limbEvent;
	idEntityPtr<class jkxSeveredLimb> serverLimb;
	jkx::limbFlight_t				  initialFlight;
	bool							  initialLimb		= false;
	bool			   noCorpse			 = true;
	int				   disintegratedLife = 0;
	int				   disintegratedTime = 0;
	int								  impactLife		= 0;
	idVec3							  impactPoint		= vec3_origin;
	idVec3			   limbPoint	= vec3_origin;
	idVec3			   limbVelocity = vec3_origin;
	const jkx::limbFlight_t *ActiveLimbJK2MP( ) const;
	void WriteLimbMP( idBitMsg &msg ) const;
	void PresentLimbMP( );
	void StopActivePowersMP( );
	int DeathAnimation( int pose ) const;
	void PresentDeathPose( );
	void ClearVisualDeathJK3MP( );
	jkx::bodyOwnerRag_t OutgoingRagJK3MP( ) const;
	jkx::bodyOwnerRag_t outgoingRag;
	idList<idJointMat>	outgoingFigure;
	idList<idJointMat>	pendingFigure;
	jkxVisualDeath	   *visualDeath = NULL;
	void SentryExplosion( int spawnId, const idVec3 &origin );
	int										   lastSentryExplosion = -1;
	int										   lastClashTime	   = -1;

	struct saberFeedback_t {
		idVec3 point;
		idVec3 normal;
		int	   life;
		int	   time;
		int	   victimSpawn;
		int	   tier;
		int	   sequence;
		bool   flare;
	};

	idStaticList<saberFeedback_t, 16> pendingSaberFeedback;
	int								  saberHitSequence	  = 0;
	int								  saberVictimSpawn	  = 0;
	int								  saberHitTime		  = 0;
	int								  saberCompTime[ 16 ] = { };
	bool							  saberFleshHit		  = false;
	int								  duelDeathFrame	  = -1;
	void QueueSaberFeedbackMP( const saberFeedback_t &feedback );
	void PlaySaberFeedbackMP( const saberFeedback_t &feedback );
	void FlushSaberFeedbackMP( );
	qhandle_t								   lightningLight	  = -1;
	void PresentForceRankMP( );
	idStr									   rankRequest;
	int										   rankLife			  = -1;
	int										   rankTeam			  = -1;
	int										   lastMastery		  = -1;
	int										   lightningFrame	  = -1;
	bool									   lightningPresented = false;
	void ClearLightning( );
	jkx::shieldShell_t shieldShell;
	void ReceiveShieldHitMP( int index, int absorbed );
	void ClearShieldHitMP( );
	void PresentShieldHitMP( );
	void PresentGearMP( );
	void ClearGearMP( );
	int			gearHandles[ 9 ] = { -1, -1, -1, -1, -1, -1, -1, -1, -1 };
	idAnimator *jetpackPose		 = NULL;
	int			flagGlow		 = -1;
	int			carriedFlag		 = -1;
	int			orbitHandles[ 6 ] = { -1, -1, -1, -1, -1, -1 };
	int shockDeadline = 0;
	int shockFrame	  = -1;
	void PresentShock( );
	void UpdateTaunt( usercmd_t &cmd );
	void EngageDuelMP( );
	void UpdatePrivateDuelMP( );
	void EndPrivateDuelMP( bool lost );
	void SendPrivateDuelMP( ) const;
	void WriteDuelMP( idBitMsg &msg ) const;
	void PresentDuelMP( ) const;
	int GestureTime( ) const;
	int saberAttackWound = 0;
	int										   saberBlockTime	= 0;
	// Local sweep result for a command whose remote hull cannot be rewound.
	int	   predictedTurnTime	 = 0;
	idVec3 predictedTurnPosition = vec3_origin;
	int	   guardTime			 = 0;
	int	   guardMove			 = 0;
	bool CanThrow( bool pull = false, bool counter = false ) const;
	void TossClientWeapon( const idVec3 &velocity );
	int selectedHoldable = 0;
	bool respawnItemHeld  = false;
	bool itemTap		  = false;
	bool itemHeld		  = false;
	bool itemAwaitRelease = true;
	int	 itemPressFrame	  = -1;
	int	 itemRequestFrame = -1;
	int	 itemRequestTag	  = 0;
	void UpdateItemButtonMP( const usercmd_t &cmd );
	void UseSelectedItemMP( int tag );
	void CycleAfterUseMP( int start );
	void ItemCueMP( const char *name );
	void ItemFailureMP( jkx::itemFailureMP_t failure );
	bool HasHoldableMP( int tag ) const;
	int selectionSerial	 = 0;

	struct equipmentMP_t {
		int			   light	= 0;
		int			   dark		= 0;
		int			   lizard	= 0;
		int			   selected = 0;
		int			   serial	= 0;
		int			   life		= -1;
		int			   time		= 0;
		int			   sequence = 0;
		int			   flags	= 0;
		int			   drone	= 0;
		int			   boon		= 0;
		jkx::jetpack_t pack;
		jkx::cloak_t   cloak;
	};

	equipmentMP_t equipment;
	int EquipmentFlagsMP( ) const;
	void WriteEquipmentMP( idBitMsg &msg ) const;
	void SendEquipmentMP( );
	void ReceiveEquipmentMP( const idBitMsg &msg, int time );
	void RestoreEquipmentMP( );
	bool portableShield = false;
	bool seeker			= false;
	int	 droneUntil = 0;
	int	 boonUntil	= 0;
	int	 lightUntil		= 0;
	int	 darkUntil		= 0;
	int	 ysalamiriUntil = 0;
	void ClearTimedPowerupsMP( );
	void RegenerateForceMP( bool special, int prePower );
	void SetWeaponReserve( int slot, int amount );
	bool CanGrabArenaItem( const idDict &args, const jkx::arenaItemDef_t &definition ) const;
	bool CanGrabTossMP( const idDict &args ) const;

	struct pickupContact_t {
		int					  spawnId;
		jkx::itemPrediction_t state;
	};

	idList<pickupContact_t> pickupContacts;
	int						pickupIndexMP = 0;
	int						pickupBlendMP = 0;
	int						pickupLifeMP  = -1;
	void ReconcilePickupsMP( bool reset );
	void StartThrowGesture( bool pull, bool counter );
	void ForceThrow( int rank, bool pull );
	void ApplyThrow( jkxMultiplayerPlayer &target, int rank, bool pull );
	void ApplyThrowFromMP( idActor &caster, int rank, bool pull );
	void ApplyLightningFromMP( idActor &caster, int rank, bool melee, const idVec3 &direction,
							   const idVec3 &impactPoint );
	bool AffectedByPowerMP( const jkx::forceUseMP_t &use, int power );
	bool ArenaPowerTargetJK3MP( int rank ) const;
	jkx::forceUseMP_t ForceUse( ) const;
	bool CanStartForcePower( int power ) const;
	void StopIneligibleForceMP( );
	void ForceTelepathy( int rank );
	void UpdateMindTrickEnts( );
	jkx::trickFade_t trickFade;
	int				 trickViewer				  = -1;
	int	 trickSpawnIds[ MAX_CLIENTS ] = { };
	int	 dangerTime					  = 0;
	int	 invulnerableTimer			  = 0;
	bool wasHidden					  = false;
	void RunHeldPowers( const usercmd_t &cmd );
	void RunForceChannels( int buttons );
	void ChargeJumpMP( const usercmd_t &cmd, bool selected );
	void ForceGrip( bool held, int rank );
	jkx::enhancementNetworkMP_t enhancementNetwork;
	bool ToggleEnhancementMP( int power );
	void UpdateEnhancementMP( );
	void ClearEnhancementMP( );
	int	 enhancementLoop = 0;
	bool seeingLoop		 = false;
	void PresentEnhancementMP( );
	void SendEnhancementMP( );
	void ReceiveEnhancementMP( const idBitMsg &msg, int time );
	void RestoreEnhancementMP( int snapshotTime );
	int AbsorbConversionMP( jkxMultiplayerPlayer &target, int rank, int spent );
	void AbsorbHitJK3MP( );
	jkx::drainNetworkMP_t drainNetwork;
	void SendDrainMP( );
	void ReceiveDrainMP( const idBitMsg &msg, int time );
	void RestoreDrainMP( int snapshotTime );
	void PresentDrainMP( );
	int drainFrame	   = -1;
	int forcePowerSoundDebounce = 0;
	void ForceDrain( bool held, bool busy, int rank );
	bool ForceShootDrain( int rank );
	void ForceDrainDamage( jkxMultiplayerPlayer &target, int rank );
	void StopDrain( );
	void StopGrip( int cooldown );
	void DoGripAction( jkxMultiplayerPlayer &target, int rank );
	void ForceShootLightning( int rank );
	void ForceLightningDamage( idEntity &victim, const idVec3 &direction, const idVec3 &impactPoint );
	idVec3 CommandEyePosition( ) const;
	void TraceForceAim( trace_t &trace, float range, int mask );
	idPlayer *AimedPlayer( float range, int mask );
};
