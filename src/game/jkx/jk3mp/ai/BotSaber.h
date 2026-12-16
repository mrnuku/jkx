#pragma once

namespace jkx {
// StandardBotAI asks for one cycle. The player decides whether to queue it.
constexpr bool BotCycleSaberJK3( int style, int offense, int health, bool saberPower ) {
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
constexpr bool BotWeaponBlockableJK3( int slot ) {
	return slot != 12 && slot != 3 && slot != 6 && ( slot < 8 || slot > 11 );
}

constexpr bool BotCanThrowJK3( int style, float distance, bool inFlight, int now, int saberThrowTime ) {
	if ( distance <= 128 || distance >= 800 ) {
		return false;
	}
	if ( inFlight ) {
		return distance > 300;
	}
	return style != 7 && saberThrowTime < now;
}
}
