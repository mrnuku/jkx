// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// bit zero is SS_NONE. Knowledge survives a hilt change, restrictions do not.
constexpr int StyleBitSP( int style ) {
	return style >= 1 && style <= 7 ? 1 << style : 0;
}

constexpr int FirstStyleSP( int mask, int fallback ) {
	for ( int i = 1; i <= 7; ++i ) {
		if ( mask & StyleBitSP( i ) ) {
			return i;
		}
	}
	return fallback;
}

constexpr int RemoveHiltStyleSP( int current, int known ) {
	return current == 6 || current == 7 ? FirstStyleSP( known, current ) : current;
}

struct saberStylesSP_t {
	int allowed;
	int forced;
};

constexpr saberStylesSP_t SaberStylesSP( int primary, bool paired, bool offhand, int single, int learnedFirst,
										 int learnedSecond, int forbiddenFirst, int forbiddenSecond ) {
	// PM_WeaponLightsaber tests the first two blades, even on a larger
	// hilt. This override precedes the full staff's forbidden styles.
	if ( !paired && ( primary & 3 ) == 1 && StyleBitSP( single ) ) {
		return { StyleBitSP( single ), single };
	}
	int allowed = 0xfe;
	if ( primary ) {
		allowed &= ~forbiddenFirst;
	}
	if ( paired && offhand ) {
		// Tavion is only available when taught by one of the active hilts.
		const int taught = ( primary ? learnedFirst : 0 ) | learnedSecond;
		allowed &= ~forbiddenSecond & ( StyleBitSP( 6 ) | ( taught & StyleBitSP( 5 ) ) );
		return { allowed, allowed == StyleBitSP( 6 ) ? 6 : 0 };
	}
	allowed &= ~StyleBitSP( 6 );
	if ( paired && primary && ( allowed & StyleBitSP( 1 ) ) ) {
		return { allowed, 1 };
	}
	return { allowed, 0 };
}

constexpr int SelectStyleSP( saberStylesSP_t styles, int selected, int current ) {
	if ( styles.forced ) {
		return styles.forced;
	}
	if ( styles.allowed & StyleBitSP( selected ) ) {
		return selected;
	}
	if ( styles.allowed & StyleBitSP( current ) ) {
		return current;
	}
	// WP_UseFirstValidSaberStyle searches allowed styles, regardless of
	// prior knowledge. A contradictory profile leaves the style unchanged.
	return FirstStyleSP( styles.allowed, StyleBitSP( current ) ? current : 2 );
}

constexpr int CycleStyleSP( saberStylesSP_t styles, int pending, int known ) {
	const int available = styles.allowed & ( known | StyleBitSP( 6 ) );
	for ( int i = 1; i <= 7; ++i ) {
		const int style = ( pending - 1 + i ) % 7 + 1;
		if ( available & StyleBitSP( style ) ) {
			return style;
		}
	}
	return pending;
}
} // namespace jkx
