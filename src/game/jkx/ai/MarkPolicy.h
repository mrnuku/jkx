#pragma once

namespace jkx {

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

// Only NPC_Mark2_Part_Explode increments the pod count. Hiding an
// unbolted surface alone does not trigger the terminal damage call.
constexpr bool MarkTerminalHit( bool second, bool bolted, bool lostLeft, bool lostRight ) {
	return second ? bolted : lostLeft && lostRight;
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
