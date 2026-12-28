// Copyright (C) 2026 JKX
#pragma once

#include "NPCLoadout.h"

namespace jkx {

// NPC_BehaviorSet_Mark1 and Mark2 disagree on guard and chase orders.
// Both campaigns and OpenJK's enabled arena sets delegate all other
// orders to the default controller.
constexpr bool MarkOrder( bool second, const char *behavior ) {
	if ( !*behavior || NPCNameMatch( behavior, "bs_default" ) || NPCNameMatch( behavior, "bs_patrol" ) ) {
		return true;
	}
	return second ? NPCNameMatch( behavior, "bs_stand_and_shoot" ) || NPCNameMatch( behavior, "bs_hunt_and_kill" )
				  : NPCNameMatch( behavior, "bs_stand_guard" );
}

constexpr bool MarkAdvance( int distanceSq, bool ready ) {
	return !ready && distanceSq > 128 * 128;
}

constexpr int MarkDamage( int damage, bool second, bool demp, bool saber ) {
	if ( demp ) {
		return damage * 5;
	}
	return !second && saber && damage > 5 ? 5 : damage;
}

// Mark I loses a weapon with each arm. The surviving arm takes every range.
constexpr bool MarkRocket( bool leftLost, bool rightLost, int distanceSquared ) {
	return leftLost || ( !rightLost && distanceSquared > 320 * 320 );
}

constexpr bool MarkBurstPause( int count, int roll ) {
	return count > 12 || ( count >= 3 && roll == 1 );
}

constexpr bool MarkPartDestroyed( bool second, int total ) {
	return total > ( second ? 1 : 40 );
}

// NPC_Mark2_Part_Explode increments the same entity field that ICARUS
// reads and writes with SET_COUNT. Hiding an unbolted pod does not count.
template<class Dict> constexpr void MarkPodLost( Dict &args ) {
	const int count = args.GetInt( "count" );
	if ( count < 0x7fffffff ) {
		args.SetInt( "count", count + 1 );
	}
}

constexpr bool MarkTerminalHit( bool second, int count, bool lostLeft, bool lostRight ) {
	return second ? count > 0 : lostLeft && lostRight;
}

enum class markStance_t {
	UP,
	DROPPING,
	DOWN,
	RISING
};
enum class markAction_t {
	HOLD,
	HUNT,
	FIRE,
	LOWER,
	DROP,
	GET_UP,
	RISE
};

// Mark II waits out downTime even if the enemy ducks behind cover.
constexpr markAction_t MarkAttack( markStance_t stance, bool clear, int distanceSquared, bool doneDown, bool doneRun ) {
	const bool advance = distanceSquared > 24 * 24;
	if ( stance == markStance_t::RISING ) {
		return markAction_t::RISE;
	}
	if ( !clear ) {
		if ( stance == markStance_t::UP ) {
			return markAction_t::HUNT;
		}
		return doneDown ? markAction_t::GET_UP : markAction_t::HOLD;
	}
	if ( stance == markStance_t::DOWN ) {
		return advance && doneDown ? markAction_t::GET_UP : markAction_t::FIRE;
	}
	if ( stance == markStance_t::DROPPING ) {
		return markAction_t::DROP;
	}
	if ( doneRun ) {
		return markAction_t::LOWER;
	}
	return advance ? markAction_t::FIRE : markAction_t::HOLD;
}

// Mark2_AttackDecision returns immediately when cover forces the droid
// upright. Rising to pursue a visible enemy still calls Mark2_BlasterAttack
// on that tick, using the short delay until the stand animation finishes.
constexpr markAction_t MarkBlasterAction( markAction_t action, markStance_t stance, bool clear, bool ready ) {
	if ( action != markAction_t::FIRE && !( action == markAction_t::GET_UP && clear ) ) {
		return markAction_t::HOLD;
	}
	if ( ready ) {
		return markAction_t::FIRE;
	}
	return stance == markStance_t::UP || action == markAction_t::GET_UP ? markAction_t::HUNT : markAction_t::HOLD;
}
}
