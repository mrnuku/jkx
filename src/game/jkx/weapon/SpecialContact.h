// Copyright (C) 2026 JKX
#pragma once

class jkxNPC;

namespace jkx {
void ContactThrowSP( idActor &target, const idVec3 &direction, float strength );
bool UpdateSpecialContactJK3( idPlayer &actor, const usercmd_t &cmd );
void ResetSpecialContactJK3( idPlayer &actor );
bool HoldGrappleVictimJK3( idActor &actor );
bool HoldGrappleVictimMP( jkxNPC &actor );
void UpdateKickJK3( idActor &actor );
void WallKickJK2( idPlayer &player, int target, const idVec3 &velocity );
} // namespace jkx
