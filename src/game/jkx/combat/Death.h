// Copyright (C) 2026 JKX
#pragma once

#include "DeathPose.h"

class idActor;
class idVec3;

namespace jkx {
bool FallingDeath( idActor &actor, const char *damageDefName );
const char *CheckSpecialDeathAnim( idActor &actor, deathMotion_t *motion = NULL );
const char *PickDeathAnim( idActor &actor, hitLoc_t region, int damage, const char *damageDefName, int cliffFall = 0,
						   const idVec3 *launch = NULL, deathMotion_t *motion = NULL );
} // namespace jkx
