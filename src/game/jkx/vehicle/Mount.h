// Copyright (C) 2026 JKX
#pragma once
#include "../../vehicle/VehicleAnimated.h"
#include "../jk3mp/vehicle/GaugeState.h"

class jkxMount : public rvVehicleAnimated {
public:
	void TouchFlightVolumesJK3MP( );
	void FlightTriggerJK3MP( idEntity &volume, bool jump );
	void FighterLookRates( float &pitch, float &yaw ) const;
	static void SetPilotLook( const idPlayer &viewer, const rvVehicle *mounted );
	bool FootPoint( bool left, idVec3 &world );
	bool DroidPoseJK3MP( bool render, idVec3 &origin, idAngles &angles );
	CLASS_PROTOTYPE( jkxMount );
	~jkxMount( ) override;
	void Spawn( );
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;
	idVec3 VehicleOrigin( ) const;
	void PilotKilledJK3SP( idActor &pilot );
	bool Fighter( ) const;
	bool UnrestrainedPitchRollJK3MP( ) const;
	void ToggleWeaponsJK3MP( );
	bool ConfiguredWalker( ) const;
	void LimitWalkerView( idPlayer &pilot ) const;
	void PredictMountJK3MP( );
	void SendGaugesJK3MP( int clientNum );
	void RecordRiderStrikeJK3MP( const idAnimBlend &animation, int pose );
	bool ReplayRiderStrikeJK3MP( idAnimator &rider, bool saber );
	bool GaugesReadyJK3MP( ) const;
	bool DisplayLockJK3MP( int &bank, int &start, bool &frozen ) const;

	const jkx::vehicleGaugeMP_t &VehicleGaugesJK3MP( ) const {
		return gauges;
	}
	void ThinkMatchPaused( int deltaMsec ) override;
	bool OwnsSeatMP( const idActor &driver ) const;
	int ReplicaSeatMP( const idActor &driver ) const;
	int BoundRiderCount( ) const override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;
	void ClientPredictionThink( ) override;
	void SendDisintegrationJK3MP( const idVec3 &point );
	bool ClientReceiveEvent( int event, int time, const idBitMsg &msg ) override;
	const idMaterial *ShieldMaterialJK3MP( ) const;
	float ShieldAlphaJK3MP( ) const;

	int ShieldDeadlineJK3MP( ) const {
		return shieldDeadline;
	}
	bool ClientStale( ) override;
	const char *ExitWeapon( ) const;
	void VehicleSightJK3MP( idVec3 &start, idVec3 &direction ) const;
	bool GetNominalShotRay( idVec3 &start, idVec3 &direction );
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 float damageScale, int location ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void DamageAtContactJK3MP( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
							   float scale, int location, const idVec3 &point );

	bool Collide( const trace_t &collision, const idVec3 &velocity ) override;
	void AbandonSpeeder( idActor *rider, const idVec3 &velocity );
	void SaberDamageJK3( idActor &attacker, const idVec3 &dir, const char *damageDefName, float scale, int location,
						 bool thrown );
	void PilotFlyBy( idActor &pilot, float distance, float enemySpeed, float alignment );
	bool RouteToGoal( const idVec3 &destination, idVec3 &waypoint );
	bool StartStrafeRam( bool right );
	float Speed( ) const {
		return speed;
	}

	int TurboTime( ) const {
		return turboTime;
	}

	int MaxHealth( ) const {
		return healthMax;
	}
	int AddDriver( int position, idActor *driver ) override;
	bool FindClearExitPoint( int pos, idVec3 &origin, idMat3 &axis ) const override;
	static void ReleaseThrownPilotJK3SP( idActor &pilot, bool bound );
	bool RemoveDriver( int position, bool force = false ) override;
	void GetEyePosition( int position, idVec3 &origin, idMat3 &axis ) override;
	void Think( ) override;
	void Present( ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	bool FindRiderExitPoint( int pos, idVec3 &origin, idMat3 &axis, const idActor *displaced ) const;
	void EjectOldPilotJK3SP( );
	enum {
		EVENT_HULL_SHIELD = rvVehicleAnimated::EVENT_MAXEVENTS,
		EVENT_HULL_DISINTEGRATE,
		EVENT_HULL_GAUGES,
		EVENT_HULL_LOCK,
		EVENT_RIDER_STRIKE,
		EVENT_HULL_RETICLE,
		EVENT_HULL_WATERJUMP
	};

	jkx::vehicleGaugeMP_t gauges;
	jkx::vehicleLockMP_t  pilotLock;
	jkx::riderStrikeMP_t  riderStrike;
	void SendRiderStrikeJK3MP( int clientNum );
	void SendInstrumentJK3MP( int clientNum, int event, const idBitMsg &msg );
	int					  nextGaugeUpdate = 0;
	void ApplyGaugesJK3MP( );
	int shieldDeadline = 0;
	void ShieldHitJK3MP( int absorbed );
	void SpawnDroidJK3MP( );
	void ReleaseDroidJK3MP( bool kill, bool vulnerableOnly = false, idEntity *credit = NULL );
	// Synchronous damage callbacks only. The caller chooses the death event before returning.
	bool selectingDeathDelay = false;
	int ApplyHullDamage( int damage, const idDict &damageDef, idEntity *inflictor ) override;
	void RechargeShields( );
	void DempShockJK3MP( bool pulse );
	void DempImpactJK3MP( );
	void SetDempDeadlineJK3MP( const char *phase, int before, int until );
	void DamageSurfaceJK3MP( const char *surface, int take );
	void DamageRegionJK3MP( int index, int take, bool force, bool collision );
	void StartDeathDelay( int delayOverride, idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir,
						  int location );
	bool CollideJK3SP( const trace_t &collision, const idVec3 &velocity );
	bool CollideJK3MP( const trace_t &collision, const idVec3 &velocity );
	void ReleaseReplicaMP( );
	void CheckPilotMP( );
	void CheckPilotTimeoutJK3( );
	void Event_VehicleSpawnScript( );
	void Event_PlayBodyAnim( const char *clip );
	void Event_HoldAnim( );
	static constexpr int maxPassengers = 10;

	// Presentation history only. Seed from the live seat after a restore.
	struct seatCamera_t {
		idVec3 target;
		idVec3 eye;
		idVec3 lateral = vec3_origin;
		int	   rider = 0;
		int	   time	 = -1;
		float  yaw	 = 0.0f;
	} seatCamera[ maxPassengers + 1 ];
	int					 passengerLife[ maxPassengers ] = { };
	int BoardPassengerMP( idActor &driver );
	bool PromotePassengerMP( );
	int			   boardingPose	 = 0;
	int			   boardingStart = 0;
	int			   pilotSpawnId	 = 0;
	int			   pilotLife	 = 0;
	idList<int>	   predictedSpeederImpacts;
	int			   modelChoice	 = -1;
	idRenderModel *exhaustModel	 = NULL;
	int			   exhaustHandle = -1;

	struct burnerPulse_t {
		int	   birth;
		int	   bolt;
		float  radiusEnd;
		float  lengthEnd;
		idVec3 origin;
		idMat3 axis;
	};

	idList<burnerPulse_t> burnerPulses;
	int					  nextBurner	= 0;
	int					  pendingBurner = -1;
	void EmitBurner( int bolt, const idVec3 &origin, const idMat3 &axis );
	void ClearExhaustMesh( );
	void StopExhaust( );
	void UpdateExhaust( );
	bool VehiclePulse( const char *tag, const char *effect, bool surface = false, idVec3 *point = NULL,
					   idVec3 *normal = NULL, const idDict *weapon = NULL );
	void UpdateSpeederEffectsJK3SP( );
	void UpdateEffectsJK3MP( );
	int nextVehicleFX = 0;
	void Event_DeathUpdate( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location );
	bool HoverSupport( float hoverHeight, float &lift, idVec3 *normal = NULL, int *waterContact = NULL,
					   int *waterLevel = NULL );
	void SetVehicleAngles( const idVec3 &normal, bool flying, float yaw, bool sliding );
	void MoveSpeeder( bool flying, float lift, const idVec3 &wishVelocity, int waterLevel, const idMat3 &commandAxis );
	float resultSpeed = -1.0f;
	bool JumpToEnemyVeh( idActor &driver, int side );
	void Event_Transfer( idEntity *rider, idEntity *pilot, int side );
	void Event_Mount( idEntity *activator );
	bool TagPoint( const char *prefix, idVec3 &point );
	void RechargeWeapons( );
	void TrackMissileJK3MP( idActor &pilot );
	bool VehicleCameraTraceJK3MP( idActor &pilot, const idVec3 &end, float best, trace_t &hit );
	void VehicleAimJK3SP( idActor &pilot, const idVec3 &muzzle, idVec3 &direction );
	void VehicleAimJK3MP( idActor &pilot, bool correct, const idVec3 &muzzle, idVec3 &direction );
	bool VehicleMuzzle( const idDict &definition, int index, idVec3 &muzzle, idVec3 &forward );
	bool LaunchVehicleShot( idEntity *owner, const idDict &definition, int index, const idVec3 &muzzle,
							const idVec3 &forward );
	void UpdateWeapons( const rvVehiclePosition &seat );
	int weaponTimeMP = 0;
	void FireVehicleWeapon( const rvVehiclePosition &seat, int slot, const char *weapon, int ammo );
	bool UpdateDriverOffset( rvVehiclePosition &seat );
	void AttachRiders( );
	static int RiderBlendJK3MP( idAnimator &body, const char *pose );
	void RunPrePhysics( ) override;
	void RunPostPhysics( ) override;
	void FinishHoverJK3MP( );
	bool WaterJumpJK3MP( int waterLevel, float lift, const idVec3 &forward );
	bool WaterJumpJK3SP( int waterLevel, float lift, const usercmd_t *command, const idVec3 &forward );
	void FinishWaterJK3SP( );
	bool   steppedJumpSP = false;
	float  waterDepthSP	 = 0;
	idVec3 waterStartSP	 = idVec3( 0, 0, 0 );
	bool   wetStepSP	 = false;
	void StepWaterJumpJK3( idVec3 velocity );
	bool LandedWaterJumpJK3( const idVec3 &velocity ) const;
	int	   waterJumpUntil		= 0;
	int	   serverWaterJumpUntil = 0;
	idVec3 waterJumpVelocity	= idVec3( 0, 0, 0 );
	int postHoverLevel = -1;
	void SetWalkerHatch( bool open );
	void DriveATST( const usercmd_t &cmd, const idAngles &angles );
	void Event_SetActor( const char *field, float value );
	void Event_SetNamedEnemy( const char *target );
	void Event_StartNavGoal( const char *goalName );
	void Event_NavGoalStatus( const char *goalName );
	void ATSTPatrol( const idVec3 *aim = NULL );
	void ATSTAttack( );
	jkxMount *AnimalUpdateLeader( );
	void AnimalDefault( );
	bool UpdateAnimalRiderJK3SP( rvVehiclePosition &seat );
	void ProcessAnimalJK3SP( const rvVehiclePosition &seat );
	void ProcessSpeederCommands( const rvVehiclePosition &seat, const idVec3 &normal, bool flying, float lift,
								 float timeModifier, float prevSpeed, int waterLevel );
	bool ArenaGroundMount( ) const;
	void ProcessGroundJK3MP( const rvVehiclePosition &seat );
	bool StrafeRam( int rightMove, bool flying );
	void DamageWalkerArmsSP( int before, int location );
	void UpdateDriverATST( idActor &driver, int buttons, const idVec3 &aim );
	bool FireATST( idEntity *owner, int index, const idVec3 &aim );
	bool LaunchShot( idEntity *owner, int index, const char *name, const idVec3 &direction, const idVec3 *target,
					 idVec3 &muzzle );
	bool FighterFailureJK3MP( const rvVehiclePosition &seat, const trace_t &ground, bool alternate,
							  bool finish = false );
	void FighterMalfunctionJK3MP( bool landing, bool valid );
	void FighterNoseJK3MP( bool valid );
	idAngles fighterImpact = idAngles( 0, 0, 0 );
	void WriteHyperspaceJK3MP( idBitMsgDelta &msg ) const;
	void ReadHyperspaceJK3MP( const idBitMsgDelta &msg );
	bool ForceHeadingJK3MP( const rvVehiclePosition &seat );
	int		 hyperSpaceTime	 = 0;
	int		 hyperSoundTime	 = 0;
	int		 turnaroundTime	 = 0;
	bool	 hyperReady		 = false;
	idAngles hyperAngles	 = idAngles( 0, 0, 0 );
	idVec3	 turnaroundPoint = vec3_origin;
	void SetFlightPose( int pose );
	void FlyFighter( const rvVehiclePosition &seat );
	void TurnFighter( const rvVehiclePosition &seat, const trace_t &ground, bool inSpace );
	void ProcessFighterJK3SP( const rvVehiclePosition &seat, const trace_t &ground, bool inSpace, idVec3 &velocity,
							  int &gravity );
	void ProcessFighterJK3MP( const rvVehiclePosition &seat, const trace_t &ground, bool inSpace, idVec3 &velocity,
							  int &gravity );
	void ProcessWalkerJK3MP( const rvVehiclePosition &seat );
	void ProcessMoveCommandsJK3( const rvVehiclePosition &seat );
	// Scoped to rvVehicle::Damage, whose synchronous Pain callback has no damage definition.
	bool walkerSaberHit = false;
	// Same physics step only. Monster slide callbacks receive velocity after clipping.
	idVec3 approachVelocity = vec3_origin;
	float speed		= 0.0f;
	int	  turboTime = 0;
};
