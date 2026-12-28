// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Jedi_Attack returns during pain before it ever asks for the hilt.
// The follower can still try, but a broken guard takes precedence over rank.
constexpr bool JediCanPullBackSaberJK3( bool following, bool hasEnemy, bool broken, bool inPain, bool exempt ) {
	return !broken && ( following || hasEnemy ) && ( !inPain || ( following && exempt ) );
}

// Close threats and incoming hilts win before the architecture LOS check.
// Zero ignores a distant contact. A negative result continues the player watch.
constexpr int JediPatrolAggressionSP( bool immediate, bool noDelay, bool player, float horizontalSquared ) {
	if ( immediate ) {
		return 3;
	}
	if ( noDelay ) {
		return horizontalSquared < 1024 * 1024 ? 20 : 0;
	}
	return player ? -1 : 3;
}

constexpr int JediFollowHealDelayJK3( bool attempt, int draw ) {
	return ( attempt ? 12000 : 1000 ) + draw;
}

// NPC_BSJedi_Default can reconsider a dead opponent even during an action.
constexpr bool JediRecheckSP( int now, int deadline, bool dead, bool buttons, bool usingPower ) {
	return now > deadline && ( dead || ( !buttons && !usingPower ) );
}

// Jedi_Hunt passes a position, not an entity hull, to STEER::Reached.
constexpr bool JediHuntReachedJK3( bool valid, float distanceSquared, bool inside ) {
	return valid && ( distanceSquared < 40 * 40 || inside );
}

// Jedi_CheckEnemyMovement deliberately lets the player connect. The
// multi-directional kicks, hilt bash and dual cuts need no named victim.
constexpr bool JediAdvanceIntoStrikeJK3( bool grounded, bool targeted, bool kick, bool multi, bool torsoStrike ) {
	return grounded && ( torsoStrike || ( kick && ( targeted || multi ) ) );
}

}
