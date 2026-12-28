// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// WP_SaberDamageTrace tests the move before granting any of these bonuses.
// The tracing blade knows which hilt struck. Its opponent only knows that
// one or both hilts might be involved and rolls for the second contribution.
constexpr int GuardPowerJK3SP( int power, bool kata, bool attacking, bool defending, bool twoHanded, bool activeOffhand,
							   int bonus, bool includeSecond, int secondBonus ) {
	return power + int( kata ) +
		   ( attacking || defending
				 ? int( twoHanded || ( !attacking && activeOffhand ) ) + bonus + ( includeSecond ? 1 + secondBonus : 0 )
				 : 0 );
}

constexpr int DisarmBonusJK3SP( bool first, int bonus, bool second, int other ) {
	return ( first ? bonus : 0 ) + ( second ? 1 + other : 0 );
}

constexpr bool ClearBlockSP( bool academy, bool projectile, bool shockedLeft, bool attack, int now, int defenseEnd ) {
	return ( projectile && ( attack || now > defenseEnd ) ) || ( academy && shockedLeft && attack );
}

constexpr bool StrongGuardBreakSP( bool academy, int attack, int defense ) {
	return attack > 2 && ( !academy || attack > defense );
}

constexpr bool CanKnockAwaySP( bool academy, int style, int power, int guard, int defense, int draw ) {
	return power < 3 && ( academy || style != 5 ) && ( guard > 2 || ( defense > 2 && draw != 0 ) );
}

}
