// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
struct ledgeDive_t {
	int	   level	= 0;
	idVec3 velocity = vec3_origin;
};

ledgeDive_t DeathLedgeDive( idActor &actor, bool firstDeath, const char *damageDefName );
void ApplyLedgeDive( idActor &actor, const ledgeDive_t &dive );
void KnockdownLedgeDive( idActor &actor, const idVec3 &pushDir );
}
