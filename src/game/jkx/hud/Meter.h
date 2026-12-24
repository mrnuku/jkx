#pragma once

namespace jkx {
// CG_DrawArmor uses a strict deadline. Academy samples the old flag for
// the last partial segment, then advances it for the next presentation.
constexpr bool ArmorTic( int now, int armor, int maximum, bool academy, int &deadline, bool &lit ) {
	const bool previous = lit;
	const bool low		= armor > 0 && ( academy ? armor * 4 < maximum : armor * 2 < maximum / 2 );
	if ( !low ) {
		lit = armor > 0;
	} else if ( deadline < now ) {
		deadline = now + ( academy ? 400 : 100 );
		lit		 = !lit;
	}
	return academy && low ? previous : lit;
}

constexpr bool ForceWarningCue( int now, int until, int &next ) {
	if ( until <= now ) {
		next = 0;
		return false;
	}
	if ( next >= now ) {
		return false;
	}
	next = now + 400;
	return true;
}

constexpr int MeterStyle( int level, bool academy, bool multiplayer ) {
	if ( level >= 1 && level <= 3 ) {
		return level - 1;
	}
	if ( academy || !multiplayer ) {
		if ( level == 4 || level == 5 ) {
			return level == 4 ? 2 : 0;
		}
		if ( academy && ( level == 6 || level == 7 ) ) {
			return 1;
		}
	}
	return -1;
}

constexpr float ForceGlow( float wave, float fraction ) {
	return 0.75f + wave * ( fraction - 1.0f ) * 0.25f;
}
} // namespace jkx
