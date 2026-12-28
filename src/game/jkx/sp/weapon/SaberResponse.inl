// Copyright (C) 2026 JKX
#include "SaberGuard.h"

namespace jkx {

// PM_WeaponLightsaber (Outcast) and PM_CheckClearSaberBlock (Academy).
// The current controller move owns the directional response, so a pain,
// weapon switch or cinematic replacement cannot consume a stale direction.
static bool ClearSaberBlockSP( const idActor &actor, saberMoveName_t move, bool attack ) {
	const bool projectile = move >= LS_REFLECT_UP && move <= LS_REFLECT_LL;
	const bool shocked	  = move == LS_PARRY_UL && actor.spawnArgs.GetInt( "shockedUntil" ) > gameLocal.time;
	return ClearBlockSP( actor.GetGameTitle( ) == GAME_JK3, projectile, shocked, attack, gameLocal.time,
						 actor.spawnArgs.GetInt( "saberDefenseDebounce" ) );
}

}
