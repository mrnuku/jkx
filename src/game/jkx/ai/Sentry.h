// Copyright (C) 2026 JKX
#pragma once

#include "NPC.h"

class jkxSentry : public jkxNPC {
public:
	CLASS_PROTOTYPE( jkxSentry );

	void Spawn( );
	void BehaviorJK3MP( );
	void DeathJK3MP( );
	void ThinkMatchPaused( int deltaMsec ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void ThinkNPC( ) override;
	void AdjustFlySpeed( idVec3 &velocity ) override;
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 float damageScale, int location ) override;

protected:
	bool CheckActions( ) override {
		return false;
	}

	void OnDeath( ) override;

private:
	void Decide( );
	void DeathEffect( );

	enum phase_t {
		SHIELDED,
		POWERUP,
		BURST,
		EXPOSED
	};

	void SetPhase( phase_t next, int duration );
	void PlayClip( const char *name, bool loop );
	bool Fire( );
	void SetHover( bool combat );
	void ResolveMuzzles( );
	void Event_UseSentry( idEntity *activator );
	void Hunt( idActor &target, bool visible );

	phase_t		  phase		 = SHIELDED;
	int			  nextAction = 0;
	int			  burstCount = 0;
	int			  totalShots = 0;
	int			  skill		 = 1;
	jointHandle_t muzzleJoints[ 3 ];
	idVec3		  muzzleOffsets[ 3 ];
};
