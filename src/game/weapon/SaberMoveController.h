#pragma once
#include "SaberMoveData.h"

class jkxSaberMoveController {
public:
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

	phase_t Phase( ) const;
	void TracePose( idActor &actor, const idVec3 &base, const idVec3 &tip ) const;
	static phase_t Phase( jkx::saberMoveName_t move );
	static jkx::saberMoveName_t Special( const char *clip );
	jkx::saberMoveName_t Successor( bool chain, jkx::saberQuadrant_t next, int style ) const;
	jkx::saberMoveName_t current	= jkx::LS_READY;
	int					 chainCount = 0;
	int BindPose( jkx::saberMoveName_t move, int style, idAnimator &animator, bool civilian = false );
	void SetMove( jkx::saberMoveName_t move );
	void Save( idSaveGame *out ) const;
	void Restore( idRestoreGame *in );
	static jkx::saberMoveName_t Cut( jkx::saberQuadrant_t start );
	static jkx::saberMoveName_t Start( jkx::saberQuadrant_t start );
	static jkx::saberMoveName_t Chain( jkx::saberQuadrant_t from, jkx::saberQuadrant_t to );
	bool CanChain( int style, jkx::saberQuadrant_t from, jkx::saberQuadrant_t to ) const;
	static idStr Clip( jkx::saberMoveName_t move, int style );
	static float Rate( jkx::saberMoveName_t move, int style, bool civilian = false );
	static jkx::saberMoveName_t Reflect( const idVec3 &offset, const idVec3 &left );
	static jkx::saberMoveName_t Defense( const char *clip, bool broken, bool missile );
	jkx::saberMoveName_t Bounce( ) const;
	static bool FullBody( jkx::saberMoveName_t move, int style );
};
