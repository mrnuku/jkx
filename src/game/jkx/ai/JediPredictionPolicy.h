// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Raven leads actors by three 100 ms decisions. Brush targets use their lower face instead.
constexpr float JediEnemyLead( float speed ) {
	return speed * 0.3f;
}

constexpr float JediEnemyRange( float distance, bool actor, float blade, float halfWidth ) {
	return actor ? distance - ( blade + halfWidth * 1.5f + 16.0f ) : distance;
}

// Academy SP deliberately has no positive test between the facing and approach bands.
constexpr bool JediStrikeRangeJK3SP( float distance, float yawDelta, bool selfMoving, float forwardSpeed,
									 float enemyApproach ) {
	return distance <= 0.0f || ( distance <= 32.0f && yawDelta >= -30.0f && yawDelta <= 30.0f ) ||
		   ( distance >= 64.0f && ( selfMoving ? forwardSpeed : enemyApproach ) >= distance );
}

} // namespace jkx
