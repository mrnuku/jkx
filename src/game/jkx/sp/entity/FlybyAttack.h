// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
bool FlybyShot( idEntity &owner, const idVec3 &origin, const idVec3 &velocity, bool paired, int soundIndex );
bool FlybyBomb( idEntity &owner, const idVec3 &origin, const idVec3 &velocity );
}
