// Copyright (C) 2026 JKX
#pragma once
#include "SaberBlade.h"

namespace jkx {
bool SaberWallEffects( idActor &actor, int index );
}

// Transient visuals are rebuilt from the live blade pose after save/load.
class jkxSaberPresentation {
public:
	jkxSaberPresentation( ) = default;
	~jkxSaberPresentation( );
	void Clear( );
	void PresentScorch( idActor &actor, const trace_t &solid, bool bladeExposed, int index = 0 );
	void ClearTrail( );
	void ReleaseTrailStrip( );
	void ClearBladeLight( );
	void ClearBladeHalo( );
	void ClearBladeStreak( );
	static void CombineLights( idActor &actor, int viewID, jkxSaberPresentation *const blades[ 8 ] );

	bool IsVisible( ) const {
		return bladeHandles[ 0 ] != -1;
	}

	qhandle_t BladeHandle( int index ) const {
		return bladeHandles[ index ];
	}

	void BindBlade( const idVec3 &origin, const idMat3 &axis );
	void UpdateBoundBlade( idActor &actor, const renderEntity_t &hilt, const renderView_t &view );
	void Present( idActor &actor, const idVec3 &base, const idVec3 &tip, const idVec3 &tint, float extension,
				  int viewID, const renderView_t *view, bool showTip, bool trailActive, bool extras,
				  float radiusScale = 1.0f, int index = 0, bool flying = false );

private:
	jkxSaberPresentation( const jkxSaberPresentation & )			= delete;
	jkxSaberPresentation &operator=( const jkxSaberPresentation & ) = delete;
	// Render-only sample. Never feed an interpolated endpoint back to a sweep.
	idVec3 localBase;
	idVec3 localTip;
	idVec3 bladeTint;
	float  bladeExtension	= 0.0f;
	float  bladeRadiusScale = 1.0f;
	bool   bound			= false;
	bool   freeTip			= false;
	bool   drawExtras		= false;
	bool   drawLight		= false;
	bool   drawBlade		= false;
	bool   combined			= false;
	idVec3 lightBase;
	idVec3 lightTip;
	void PresentBladeHalo( const idVec3 &base, const idVec3 &tip, const idVec3 &tint, const renderView_t &view,
						   bool firstPerson, idActor &actor, int viewID );
	void PresentBladeStreak( const idVec3 &base, const idVec3 &tip, const idVec3 &tint, const renderView_t &view,
							 bool firstPerson, idActor &actor, int viewID );
	void PresentTrail( const idVec3 &base, const idVec3 &tip, const idMaterial *material, const idVec3 &tint,
					   idActor &actor, int viewID, int life, bool sword );
	qhandle_t			 bladeHandles[ jkx::SABER_BLADE_PARTS ] = { -1, -1, -1 };
	qhandle_t			 bladeLightHandle						= -1;
	idRenderModel		*haloModel								= NULL;
	float				 haloModelScale							= 0.0f;
	qhandle_t			 haloHandle								= -1;
	qhandle_t			 streakHandle							= -1;
	static constexpr int TRAIL_SAMPLES							= 24;

	struct trailPose_t {
		idVec3 base;
		idVec3 tip;
		int	   time = 0;
		bool   breakAfter = false;
	};

	trailPose_t	   trail[ TRAIL_SAMPLES ];
	trailPose_t	   idlePose;
	bool		   haveIdlePose = false;
	idRenderModel *trailModel	= NULL;
	qhandle_t	   trailHandle	= -1;
	int			   trailCount	= 0;
	int			   trailLife	= 0;
	bool		   swordTrail	= false;
	idVec3		   scorchPoint	= vec3_origin;
	idVec3		   scorchNormal = vec3_origin;
	int			   scorchFrame	= -1;
	int			   scorchEntity = ENTITYNUM_NONE;
};
