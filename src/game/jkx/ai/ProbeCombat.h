// Copyright (C) 2026 JKX
#pragma once

#include "ProbeFlight.h"

namespace jkx {
float ProbeStrafe( idActor &actor, const idVec3 &left, idVec3 &velocity, const char *deadline, bool remote );
bool ProbeFire( idActor &actor, idActor &target, int skill, bool remote );
} // namespace jkx
