// Copyright (C) 2026 JKX
#pragma once
#include "SaberLock.h"

class jkxSaberMoveController {
public:
	static bool UsesAcademyReturns( const idActor &actor );
	enum phase_t {
		PHASE_NONE,
		PHASE_START,
		PHASE_STRIKE,
		PHASE_TRANSITION,
		PHASE_RETURN,
		PHASE_RECOIL,
		PHASE_GUARD,
		PHASE_SPECIAL
	};

	// Game-only contents bit for Outcast saber guards.
	static constexpr int HELD_GUARD_CONTENTS = BIT( 28 );
	static constexpr int FLIGHT_GUARD_ID	 = 16;
	static void UpdateFlightGuardMP( idActor &actor, const idVec3 &position, bool active );
	static bool IgnoreRearBolt( const idEntity *wielder, const idEntity &moving );

	static int FlyingHiltMask( bool lit ) {
		return lit ? MASK_SOLID | HELD_GUARD_CONTENTS : MASK_SOLID;
	}
	idVec3 ReflectedBoltDirection( idActor &wielder, idEntity *enemy, idEntity *shooter, const idVec3 &origin,
								   const idVec3 &incoming, const idVec3 &forward, int rank, bool trace ) const;
	static idVec3 ReflectedMissileDirection( idActor &wielder, idEntity *enemy, idEntity *shooter, const idVec3 &origin,
											 const idVec3 &incoming, const idVec3 &forward, int rank,
											 jkx::saberMoveName_t move, bool saber, bool inFlight, bool trace );
	phase_t Phase( ) const;
	void TracePose( idActor &actor, const idVec3 &base, const idVec3 &tip ) const;
	static phase_t Phase( jkx::saberMoveName_t move );
	static jkx::saberMoveName_t Special( const char *clip );
	jkx::saberMoveName_t Successor( const idActor &actor, bool chain, jkx::saberQuadrant_t next, int style,
									jkx::saberMoveName_t intent = jkx::LS_NONE, bool npc = false,
									bool neutral = false );

	jkx::saberMoveName_t Current( ) const {
		return current;
	}

	void Reset( );

	int ChainCount( ) const {
		return saberAttackChainCount;
	}

	void RestoreMove( jkx::saberMoveName_t move, int start, int end, int chain ) {
		current				  = move;
		startTime			  = start;
		endTime				  = end;
		saberAttackChainCount = chain;
	}

	struct replayBlade_t {
		idVec3				 base		  = vec3_origin;
		idVec3				 tip		  = vec3_origin;
		idVec3				 previousBase = vec3_origin;
		idVec3				 previousTip  = vec3_origin;
		jkx::saberMoveName_t move		  = jkx::LS_NONE;
		int					 time		  = -1;
	};

	static bool ReplayGuard( idActor &owner, int index, idActor &defender, int guardIndex, const idVec3 &base,
							 const idVec3 &tip, const idVec3 &previousBase, const idVec3 &previousTip,
							 const replayBlade_t &other, bool continuous, float &distance, float &fraction );
	static bool LeadHeldBladeJK3MP( idActor &actor, idVec3 &base, idVec3 &tip );
	void SubmitBlade( idActor &actor, const idVec3 &base, const idVec3 &tip, int style, bool attackWindow,
					  int bladeIndex, bool hitWall );
	void ResetBladeSample( int bladeIndex );

	int PrimaryBladeBase( idVec3 &base ) const {
		base = primaryVisualBase;
		return histories[ 0 ].time;
	}

	bool ReadBladeSample( int index, int frame, idVec3 &base, idVec3 &tip ) const {
		if ( index < 0 || index >= 16 || histories[ index ].frame < 0 || histories[ index ].frame < frame - 1 ||
			 histories[ index ].frame > frame ) {
			return false;
		}
		base = histories[ index ].base;
		tip	 = histories[ index ].tip;
		return ( tip - base ).LengthSqr( ) > 0.0f;
	}
	bool SubmitThrow( idActor &actor, const idVec3 &hilt, const idVec3 &base, const idVec3 &tip, const idVec3 &oldBase,
					  const idVec3 &oldTip, bool previous, bool returning, int index = 0 );
	void SubmitExtraThrow( idActor &actor, const idVec3 &hilt, const idVec3 &base, const idVec3 &tip, bool returning,
						   int index );
	void ClearBladeHistory( );

	static bool IsPaired( idEntity *entity );
	static bool AllowForceThrow( idActor &actor, bool pull, int rank );
	static bool InKnockaway( idEntity *entity );

	bool PairedWith( const idActor &other ) const {
		return Paired( ) && partner.GetEntity( ) == &other;
	}
	bool Paired( ) const {
		return lockPose != jkx::LOCK_NONE;
	}

	jkx::saberLockPose_t PlayingLock( idActor &actor ) const;
	bool PushSaberLock( int rank );
	bool UpdateSaberLock( idActor &actor, bool interrupted );
	void WriteLock( idBitMsgDelta &msg ) const;

	struct lockSnapshot_t {
		int pose;
		int other;
		int deadline;
		int frame;
		int hits;
		int release;
	};

	static lockSnapshot_t LockSnapshot( const idBitMsgDelta &msg );
	int LockChain( ) const;
	static bool ReadLock( const lockSnapshot_t &state, int chain, jkxSaberMoveController *controller,
						  idPlayer *player );
	static bool BeginKyleGrab( idActor &attacker, idActor &victim, bool throwGrab );
	static bool BeginSaberLock( idActor &a, idActor &b, jkx::saberMoveName_t cut );

	static void ResolveContacts( );
	static void InvalidateHeldPose( idActor &actor, bool primary = true, bool secondary = true );
	static void Discontinuity( idEntity &entity );
	static void ProbeVictims( idActor &actor, idActor &first, idActor &second );

	enum event_t {
		ADVANCE,
		BLADE_CONTACT,
		BOLT_CONTACT,
		JUMP_ATTACK,
		PREDICTED_GUARD,
		PARRY_COUNTER,
		INCOMING_MISSILE
	};

	int StartTime( ) const {
		return startTime;
	}

	int EndTime( ) const {
		return endTime;
	}

	int LockWeaponUntil( ) const {
		return Max( releaseEnd, weaponReadyAfterLock );
	}

	bool Committed( ) const;

	bool AttackingBlade( ) const {
		const phase_t phase = Phase( );
		return phase == PHASE_START || phase == PHASE_STRIKE || phase == PHASE_SPECIAL || phase == PHASE_TRANSITION;
	}

	static jkx::saberMoveName_t DualAttackNPCJK3SP( idActor &actor, jkx::saberMoveName_t move, int rank,
													bool controlled );
	static bool SaberTargetMP( idActor &actor, const idVec3 &direction, bool mirror, bool academy );
	bool AttackNPCJK3MP( idActor &actor, jkx::saberMoveName_t move, int style );
	void UpdateNPCJK3MP( idActor &actor, int style );
	static void ResolveNPCJK3MP( );

	jkx::saberBlocking_t Blocking( ) const {
		return jkx::saberMoveData[ current ].blocking;
	}

	template<class Binding>
	bool Play( idActor &actor, jkx::saberMoveName_t move, int style, bool stationary, bool civilian, event_t event,
			   float length, const Binding &bind ) {
		if ( !MayStart( actor, move, event ) ) {
			return false;
		}
		const idStr clip = Clip( move, style );
		const bool	both = stationary || FullBody( move, style );
		const int	anim = actor.GetAnimator( )->GetAnim( clip );
		if ( anim == 0 || !bind( anim, jkx::saberMoveData[ move ].blendTime, both ) ) {
			return false;
		}
		if ( length > 1.0f ) {
			PlaySwingSound( actor, move, style );
		}
		BindPose( actor, move, style, civilian, both, event );
		return true;
	}
	void Save( idSaveGame *out ) const;
	void Restore( idRestoreGame *in );
	void RestoreLockPose( idActor &actor );
	static jkx::saberMoveName_t AttackMoveForQuad( jkx::saberQuadrant_t quad );
	static jkx::saberMoveName_t Start( jkx::saberQuadrant_t start );
	static jkx::saberMoveName_t Chain( jkx::saberQuadrant_t from, jkx::saberQuadrant_t to );
	bool CanChain( const idActor &actor, int style, jkx::saberQuadrant_t from, jkx::saberQuadrant_t to,
				   bool namedMoves = true ) const;
	static idStr Clip( jkx::saberMoveName_t move, int style );
	static float Rate( jkx::saberMoveName_t move, int style, bool civilian = false );
	static jkx::saberMoveName_t Defense( const char *clip, bool broken, bool missile );
	jkx::saberMoveName_t Bounce( ) const;
	static bool FullBody( jkx::saberMoveName_t move, int style );

private:
	void PlaySwingSound( idActor &actor, jkx::saberMoveName_t move, int style ) const;
	idEntityPtr<idActor> partner;
	idStr				 lockClipJK3;
	bool				 incrementJK3 = false;
	const char *HeldLockClip( ) const;
	jkx::saberLockPose_t lockPose	 = jkx::LOCK_NONE;
	int					 lockFrame	 = 0;
	int					 lockBlendFrom		  = 0;
	int					 lockBlendStart		  = 0;
	int					 saberLockTime		  = 0;
	int					 nextPress	 = 0;
	bool				 pressed	 = false;
	int					 releaseAnim = 0;
	int					 releaseEnd	 = 0;
	int					 weaponReadyAfterLock = 0;
	int					 saberLockHits		  = 0;
	int					 networkRelease		  = 0;
	int					 lockPairMP			  = 0;
	idVec3				 lockHand			  = vec3_origin;
	idVec3				 lockMomentum		  = vec3_origin;
	int					 lockSampleTime		  = -1;
	idList<int>			 pendingLockTaps;
	int					 lockSnapshotTime	  = 0;
	int					 lockPushTime		  = 0;
	int					 lockPushHits		  = 0;
	int					 predictedRelease	  = 0;
	int					 releaseDisplayOffset = 0;
	int					 predictedBreak		  = 0;
	bool PredictLockPose( idPlayer &player );
	void ReleaseDuel( idActor &actor, idActor &other, int result, bool shove );
	void PlayLockRelease( idActor &actor, const jkx::lockRelease_t &release );
	void BreakSaberLock( idActor &actor, jkx::saberLockResult_t result, bool winner, bool animate,
						 jkx::lockFinisher_t finisher = jkx::LOCK_FINISH_NONE, bool superBreakSP = false );
	void ShowFrame( idActor &actor );
	int Pressure( idActor &actor, bool &push );

	struct bladeHistory_t {
		idClipModel guard;
		int			frame = -1;
		int			time  = -1;
		idVec3		base  = vec3_origin;
		idVec3		tip	  = vec3_origin;
	};

	bladeHistory_t histories[ 16 ];
	idVec3		   primaryVisualBase = vec3_origin; // Camera sample, independent of arena combat extrapolation.
	idClipModel	   flightGuard;
	void UpdateGuardClip( idActor &actor, const idVec3 &base, const idVec3 &tip, bool defending, int bladeIndex );
	void SetSaberMove( jkx::saberMoveName_t newMove );
	jkx::saberMoveName_t current	= jkx::LS_READY;
	int					 saberAttackChainCount = 0;
	int					 startTime	= 0;
	int					 endTime	= 0;
	bool MayStart( idActor &actor, jkx::saberMoveName_t move, event_t event ) const;
	void BindPose( idActor &actor, jkx::saberMoveName_t move, int style, bool civilian, bool both, event_t event );
};
