// Copyright (C) 2026 JKX
#pragma once

#include "../../sp/ai/Scout.h"

class idEntity;
class idVec3;
class jkxNPC;

namespace jkx {
bool SquadRouteJK3MP( jkxNPC &actor, const idVec3 &destination, idEntity *target );

// ST_Commander checks lost contact before volunteering to approach a
// protected enemy. Only the latter consumes the roam gate and random draw.
constexpr bool ApproachEnemyJK3MP( int sinceClear, bool roamDone ) {
	return sinceClear > 5000 && roamDone;
}

constexpr bool ArrivedJK3MP( bool tracking, bool reached, bool visible, bool clear, float distanceSq ) {
	// Direct pursuit needs a clear shot. At a temporary goal the Outcast
	// scout's close LOS exception survives in codemp, unlike Academy SP.
	return tracking ? ScoutReachedSP( false, reached, visible, false, distanceSq ) : visible && clear;
}

constexpr bool PassSquadGoalJK3MP( bool blocked, bool script, bool sameSquad, bool sameEnemy ) {
	return blocked && !script && sameSquad && sameEnemy;
}

constexpr int NextSquadMemberJK3MP( int current, int members ) {
	return current + 1 >= members ? 0 : current + 1;
}

// ST_Move holds immediately on contact with the enemy. Native obstacle
// avoidance can still route around other contacts until navigation fails.
constexpr bool HoldPositionJK3MP( bool enemyContact, bool blocked, bool transferred ) {
	return enemyContact || ( blocked && !transferred );
}

constexpr bool AvoidCloseThreatJK3MP( bool inPVS, bool transitioning, bool unsafeRocket, bool exposed, bool saber,
									  float distanceSq ) {
	return inPVS && !transitioning && ( unsafeRocket || ( exposed && saber && distanceSq < 256 * 256 ) );
}
}
