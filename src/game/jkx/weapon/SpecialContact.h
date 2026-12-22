#pragma once

namespace jkx {
bool UpdateSpecialContactJK3( idPlayer &actor, const usercmd_t &cmd );
void ResetSpecialContactJK3( idPlayer &actor );
bool HoldGrappleVictimJK3( idActor &actor );
void UpdateKickJK3( idActor &actor );
void WallKickJK2( idPlayer &player, int target, const idVec3 &velocity );
} // namespace jkx
