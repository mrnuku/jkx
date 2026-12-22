#pragma once

namespace jkx {

// NPC_RunBehavior reaches these classes only in the enemy team switch.
// The stock free Howler still receives its class-specific pain callback.
constexpr bool CreatureBehaviorJK3MP( bool enemyTeam, bool forcedMarch, bool saber, bool standardOrder ) {
	return enemyTeam && !forcedMarch && !saber && standardOrder;
}

constexpr int CreaturePainJK3MP( bool mine, int damage ) {
	return damage < 10 ? 0 : mine ? 1350 : 2900;
}

constexpr bool CreatureAdvanceJK3MP( float distanceSq, bool waiting, bool attackDone ) {
	return ( distanceSq > 54 * 54 || waiting ) && attackDone;
}

struct creatureStrike_t {
	const char *clip;
	int			duration;
	int			delay;
	bool		heavy;
};

constexpr creatureStrike_t CreatureStrikeJK3MP( bool mine, bool high, bool shortStrike, bool heavy ) {
	if ( !mine ) {
		return { "BOTH_ATTACK1", 1700, 200, false };
	}
	if ( high ) {
		return { "BOTH_ATTACK4", 1750, 950, true };
	}
	if ( !shortStrike ) {
		return { "BOTH_ATTACK2", 1250, 700, false };
	}
	return heavy ? creatureStrike_t{ "BOTH_ATTACK3", 850, 400, true }
				 : creatureStrike_t{ "BOTH_ATTACK1", 850, 450, false };
}

} // namespace jkx
