// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CG_DrawNumField advances past zero-fill glyphs by two extra pixels.
// Real digits use a single pixel gap, even in a zero-filled field.
constexpr int DialDigitStep( int width, bool padding ) {
	return width + ( padding ? 2 : 1 );
}

constexpr float DialSegment( float level, int drawn ) {
	const float rest = level - drawn;
	return rest <= 0 ? 0 : rest >= 1 ? 1 : rest;
}

// Academy MP stores the health/armor increment in an int. Only those
// two bars truncate the quarter (visible with Siege class maxima).
constexpr float VitalLevelJK3( int value, int maximum, bool arena ) {
	if ( arena ) {
		const int step = maximum / 4;
		return step > 0 ? float( value ) / step : value > 0 ? 4.0f : 0.0f;
	}
	return maximum > 0 ? 4.0f * value / maximum : 0.0f;
}

constexpr bool AmmoGainSP( int now, int rounds, int &previous, int &until ) {
	if ( rounds > ( previous > 0 ? previous : 0 ) ) {
		until = now + 200;
	}
	previous = rounds;
	return now < until;
}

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
