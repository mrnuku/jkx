#include "JKXSaberOffense.h"
#include "JKXSaberBlade.h"
#pragma once

class rvWeaponJKXSaber : public rvWeapon {
public:
	CLASS_PROTOTYPE( rvWeaponJKXSaber );

	~rvWeaponJKXSaber( ) override;
	void Spawn( );
	void Think( ) override;
	void CleanupWeapon( ) override;
	bool GuardJKXBolt( ) override;
	bool ToggleJKXSaber( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	int OffenseRank( ) const;
	bool ReadBladeSocket( idVec3 &origin, idMat3 &axis );
	bool UpdateHandMount( );
	void StopSwing( );
	void PresentBlade( );
	bool StartThrow( );
	void UpdateThrow( );
	void ClearThrow( );
	void ReturnThrow( );
	bool ThrowContact( const trace_t &trace, const idVec3 &direction );
	idVec3 ThrowTarget( int rank ) const;
	bool PresentFirstPersonHilt( idVec3 &base, idMat3 &socket );
	void ClearFirstPersonHilt( );
	void PresentBladeLight( const idVec3 &origin, float extension, const idVec3 &tint, bool blue );
	void ClearBladeLight( );
	void PresentBladeHalo( const idVec3 &base, const idVec3 &tip, const idVec3 &tint, const renderView_t &view,
						   bool firstPerson );
	void ClearBladeHalo( );
	void PresentBladeStreak( const idVec3 &base, const idVec3 &tip, const idVec3 &tint, const renderView_t &view,
							 bool firstPerson );
	void ClearBladeStreak( );
	void ClearBlade( bool playOff );
	float CurrentBladeLength( ) const;
	void SetBladeTravel( bool extend, bool playPose = true );
	bool TraceBlade( idVec3 &base, idVec3 &tip, trace_t &trace );
	void PresentScorch( const trace_t &solid, bool bladeExposed );
	void PresentContact( const idVec3 &base, const idVec3 &tip, const trace_t &trace, bool striking );
	void ClearTrail( );
	void PresentTrail( const idVec3 &base, const idVec3 &tip, const idMaterial *material, const idVec3 &tint );
	const char *SelectSpecial( int style, idVec3 &velocity ) const;
	bool StartSpecial( const char *clip, const idVec3 &velocity, int rank );
	bool StartMove( const char *clip, int blendMsec, bool fullBody );
	stateResult_t AdvancePlayerAttack( );

	enum phase_t {
		PHASE_NONE,
		PHASE_START,
		PHASE_STRIKE,
		PHASE_TRANSITION,
		PHASE_RETURN,
		PHASE_SPECIAL
	};

	stateResult_t State_Raise( const stateParms_t &parms );
	stateResult_t State_Lower( const stateParms_t &parms );
	stateResult_t State_Idle( const stateParms_t &parms );
	stateResult_t State_Fire( const stateParms_t &parms );
	CLASS_STATES_PROTOTYPE( rvWeaponJKXSaber );

	enum flight_t {
		FLIGHT_HELD,
		FLIGHT_OUTBOUND,
		FLIGHT_RETURNING
	};

	flight_t  flight		   = FLIGHT_HELD;
	qhandle_t thrownHiltHandle = -1;
	bool	  altHeld		   = false;
	bool	  flightPrevious   = false;
	idVec3	  flightOldBase	   = vec3_origin;
	idVec3	  flightOldTip	   = vec3_origin;

	struct flightSweep_t {
		rvWeaponJKXSaber &weapon;
		bool operator( )( const idVec3 &base, const idVec3 &tip ) const;
	};

	jkx::saberOffense_t	 swing;
	int					 actorAttack							= 0;
	int					 nextAttackTime							= 0;
	bool				 handMountReady							= false;
	int					 ignitionPose							= 0;
	bool				 bladeAudible							= false;
	qhandle_t			 bladeHandles[ jkx::SABER_BLADE_PARTS ] = { -1, -1, -1, -1 };
	qhandle_t			 firstPersonHiltHandle					= -1;
	qhandle_t			 bladeLightHandle						= -1;
	idRenderModel		*haloModel								= NULL;
	float				 haloModelScale							= 0.0f;
	qhandle_t			 haloHandle								= -1;
	qhandle_t			 streakHandle							= -1;
	static constexpr int TRAIL_SAMPLES							= 6;

	struct trailPose_t {
		idVec3 base;
		idVec3 tip;
		int	   time = 0;
	};

	trailPose_t			 trail[ TRAIL_SAMPLES ];
	idRenderModel		*trailModel			= NULL;
	qhandle_t			 trailHandle		= -1;
	int					 trailCount			= 0;
	int					 lastGroundTime		= -1000;
	int					 lastStationaryTime = -1000;
	int					 chainCount			= 0;
	int					 nextContactTime	= 0;
	idVec3				 scorchPoint		= vec3_origin;
	idVec3				 scorchNormal		= vec3_origin;
	int					 scorchFrame		= -1;
	int					 scorchEntity		= ENTITYNUM_NONE;
	int					 travelStart		= 0;
	int					 travelDuration		= 1;
	float				 travelLength		= 0.0f;
	bool				 bladeExtending		= false;
	phase_t				 phase				= PHASE_NONE;
	jkx::saberQuadrant_t strikeStart		= jkx::SABER_R;
	jkx::saberQuadrant_t strikeEnd			= jkx::SABER_R;
	int					 moveStyle			= 2;
	bool				 attackFullBody		= false;
};
