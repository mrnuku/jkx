// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Raven d71d53e halves the complete Academy roll, including equipment and
// difficulty. OpenJK later removed that final scale. Outcast uses rank alone
// plus difficulty, including during Rage and its recovery.
constexpr int LockPressureSP( bool academy, int base, int skillRoll, int characterRoll, int bonus, bool twoHanded,
							  bool offhand, int secondBonus, int rage, bool recovering ) {
	const int strength = base + skillRoll;
	return academy ? ( strength + characterRoll + bonus + int( twoHanded ) + ( offhand ? 1 + secondBonus : 0 ) +
					   ( rage ? rage : -int( recovering ) ) + 1 ) /
						 2
				   : strength;
}

// Only the boss exception consumes a draw in the Academy release. The
// extra test against victory strength is commented out in PM_SaberLockBreak.
constexpr bool LockSuperBreakJK3SP( bool victory, bool boss, int bossRoll ) {
	return victory && ( !boss || bossRoll == 0 );
}

constexpr int LockDisarmStrengthJK3SP( int strength, int disarmBonus, bool twoHanded, bool offhand, int rage,
									   bool recovering, bool loserRecovering ) {
	return strength + disarmBonus * 2 - ( twoHanded || offhand ? 2 : 0 ) + ( rage ? rage : -int( recovering ) ) +
		   int( loserRecovering );
}

constexpr bool LockHandChanceJK3SP( bool pairedStyle, bool superBreak, bool player, bool master, int health ) {
	return !pairedStyle && !superBreak && ( player ? health <= 25 : !master || health <= 50 );
}

}
