// Copyright (C) 2026 JKX
#pragma once

#include "Infantry.h"
#include "../../ai/SquadTactics.h"

namespace jkx {
// JET_FlyStart has no duration argument in Raven. Even a waypoint or a
// trigger that starts Fett's jets must use his finite seeker timer.
constexpr int JetDeadlineJK3( bool boba, int now, int duration ) {
	return boba ? now + duration : -1;
}

constexpr bool JetJumpSightJK3( bool visible, int elapsed, float yaw, float pitch ) {
	return ( visible || elapsed < 500 ) && yaw <= 20 && pitch <= 60;
}

constexpr bool JetBounceJK3( bool boba, bool officer ) {
	return !boba && officer;
}

// JET_Flying checks the move state. Boba's finite jetPackTime is
// not an independent request to shut the pack off when it expires.
constexpr bool StopJetJK3SP( int pack, bool interrupted, bool landed, bool waypoint, bool officer, bool enemy ) {
	return pack != 0 && ( interrupted || landed || ( !waypoint && !officer && !enemy ) );
}

constexpr int RocketPointFlagsJK3( float horizontalSquared ) {
	return jk2::CP_CLEAR | ( horizontalSquared > 2048 * 2048 ? jk2::CP_APPROACH_ENEMY
							 : horizontalSquared < 256 * 256 ? jk2::CP_RETREAT
															 : jk2::CP_ANY );
}

constexpr bool RocketDampedJK3( int now, int scriptUntil, int damageUntil ) {
	return now < scriptUntil || now < damageUntil;
}

// RT_Flying_MaintainHeight releases control one tick before RT_Flying_Hunt.
constexpr bool RocketHeightControlJK3( int now, int pushUntil ) {
	return now >= pushUntil;
}

constexpr bool RocketHuntControlJK3( int now, int pushUntil ) {
	return now > pushUntil;
}

constexpr float RocketFrictionJK3( float speed, float threshold = 1.0f ) {
	const float reduced = speed * 0.7f;
	return reduced > -threshold && reduced < threshold ? 0.0f : reduced;
}

constexpr float RocketLiftJK3( float speed, bool regular ) {
	return speed < 300 ? speed + 150 : regular ? speed : 300;
}

// The original Academy flight controller gives flanking moves a longer coast.
constexpr int RocketStrafeTimeJK3( bool regular, float randomUnit ) {
	return ( regular ? 1500 : 3500 ) + int( randomUnit * 500 );
}

constexpr bool RocketClearAlternateJK3( weapon_t weapon, bool alternate, float distanceSquared ) {
	return alternate && distanceSquared < 128 * 128 &&
		   ( weapon == weapon_t::WP_REPEATER || weapon == weapon_t::WP_FLECHETTE );
}

constexpr bool RocketCoverWindowJK3( bool ally, bool cone, int seen, int now ) {
	return !ally && cone && seen > 0 && now - seen < 10000;
}

// RT_FireDecide extends ordinary covering fire's explosive distances to the
// primary concussion round. Its alternate beam still takes the short limits.
inline bool RocketCoverImpactJK3( weapon_t weapon, bool alternate, int age, float muzzleSquared, float lastSquared ) {
	return jk2::CoverFireImpact( weapon == weapon_t::WP_CONCUSSION && !alternate ? weapon_t::WP_ROCKET_LAUNCHER
																				 : weapon,
								 alternate, age, muzzleSquared, lastSquared );
}

constexpr bool RocketConcussionAltJK3( bool primary, int draw ) {
	return primary && draw != 0;
}
}
