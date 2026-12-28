// Copyright (C) 2026 JKX
#pragma once

#include "HitRegion.h"

namespace jkx {
int PickSaberPainAnim( idAnimator &animator );
hitLoc_t PainLocation( idActor &actor, idEntity *inflictor, int location );
void ChoosePainAnimation( idActor &actor, idStr &painAnim, const char *damageDefName, hitLoc_t region );
}
