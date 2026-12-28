// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// StandardBotAI asks for one cycle. The player decides whether to queue it.
constexpr bool BotCycleSaberMP( int style, int offense, int health, bool saberPower ) {
	if ( style == 6 || style == 7 || offense < 1 ) {
		return false;
	}
	if ( health > 75 && offense > 2 ) {
		return saberPower && style != 3;
	}
	if ( health > 40 && offense > 1 ) {
		return style != 2;
	}
	return style != 1;
}

// JKX inventory slots, not the numerical codemp WP_* values.
constexpr bool BotWeaponBlockableMP( int slot ) {
	return slot != 15 && slot != 12 && slot != 3 && slot != 6 && ( slot < 8 || slot > 11 );
}

constexpr bool BotCanThrowMP( int style, float distance, bool inFlight, int now, int saberThrowTime ) {
	if ( distance <= 128 || distance >= 800 ) {
		return false;
	}
	if ( inFlight ) {
		return distance > 300;
	}
	return style != 7 && saberThrowTime < now;
}

constexpr bool BotSaberPauseMP( bool special, float distance, int now, int nextBack, int backing, int still,
								int nextStill ) {
	return !special && distance > 90 && nextBack > now && backing > now && still < now && nextStill < now;
}

// In both releases the running timer is independent of weapon and distance.
// OpenJK later grouped the timer and Academy spin check inside the close test.
constexpr bool BotSaberBackMP( bool saber, float distance, int roll, int now, int nextBack, int backing,
							   bool spinning ) {
	return ( saber && distance < 80 && roll < 8 && nextBack < now ) || backing > now || spinning;
}

// Academy checks the starting point first and stops short of the desired range.
constexpr int BotSaberBackDistanceMP( bool academy, bool spinning ) {
	return academy ? ( spinning ? 192 : 0 ) : 64;
}

constexpr bool BotSaberAttackMP( bool attack, bool defending, int enemySlot, bool locked, int roll ) {
	return locked ? roll < 5 : attack && !( defending && enemySlot >= 0 && BotWeaponBlockableMP( enemySlot ) );
}
}
