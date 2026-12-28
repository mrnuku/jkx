// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr int troopLimit = 7;

constexpr bool TroopJoinJK3( bool merge, int ownCount, int otherCount, float distanceSquared, float nearest ) {
	const float limit = merge ? 500.0f : 1000.0f;
	return ownCount + otherCount <= troopLimit && distanceSquared < limit * limit && distanceSquared < nearest;
}

// SP_misc_turret omits SVF_NONNPC_ENEMY on the turbo cannon. A
// deployed sentry has the same noDamageTeam test as an ordinary turret.
constexpr bool TroopTurretJK3( bool turbo, int protectedTeam, int observerTeam ) {
	return !turbo && protectedTeam != observerTeam;
}

// CalcEntitySpot(SPOT_HEAD) removes the player's lean after the scan
// used the actual eye point. idTech's second basis vector points left.
template<class Point> constexpr Point TroopHeadJK3( const Point &eye, const Point &left, int lean ) {
	return eye + left * lean;
}

constexpr bool TroopSight( float distance, float range, float alignment, bool saber ) {
	return distance < range && alignment * ( saber ? 0.9f : 0.8f ) > 0.1f;
}

constexpr float TroopResultSpeedJK3( float distance, int msec ) {
	return msec > 0 ? ( distance / msec ) * 1000.0f : 0.0f;
}

constexpr bool TroopHearing( float distance, float range, float speedRatio, bool saber ) {
	const float noise = 0.1f + speedRatio + ( saber ? 0.2f : 0.0f );
	return distance < range && ( noise < 1 ? noise : 1 ) * ( 1 - distance / range ) > 0.3f;
}

enum class troopOrder_t {
	NONE,
	REGROUP,
	SEARCH,
	COVER,
	FORMATION,
	LINE,
	FLANK,
	SURROUND
};

constexpr troopOrder_t TroopOrder( troopOrder_t current, int elapsed, bool formed, bool visited, int count ) {
	if ( elapsed < 2000 ) {
		// Once engaged, stay with the selected tactic. The proposed timer
		// for rotating tactics and SufficientCoverNearby never shipped.
		if ( current >= troopOrder_t::LINE ) {
			return current;
		}
		return !formed ? troopOrder_t::SURROUND : count > 4 ? troopOrder_t::FLANK : troopOrder_t::LINE;
	}
	if ( !formed || visited ) {
		return formed ? troopOrder_t::SEARCH : troopOrder_t::REGROUP;
	}
	return elapsed < 10000 ? troopOrder_t::COVER : troopOrder_t::FORMATION;
}

constexpr bool TroopTooClose( int slot, int other, float distanceSquared ) {
	return other < slot && distanceSquared < 37.5f * 37.5f;
}

constexpr bool TroopClearShot( float alignment, bool hitTarget, float fraction ) {
	return alignment > 0.95f && fraction > 0 && ( hitTarget || fraction > 0.9f );
}

constexpr bool TroopFireFromRoute( bool combatPoint, bool clear, bool failed, int stalled ) {
	return ( combatPoint && clear ) || failed || stalled > 4000;
}

constexpr int TroopSmackDeadline( int now, int end ) {
	return now + ( end - now ) / 4;
}

constexpr bool TroopSmackReach( float distance ) {
	return distance > 0 && distance < 100;
}

} // namespace jkx
