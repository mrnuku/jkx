// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
struct styleChoicesSP_t {
	int first;
	int alternate;
};

constexpr styleChoicesSP_t FightingStyleChoicesSP( int known ) {
	// UI_UpdateFightingStyleChoices tests Fast first, even for Fast + Strong.
	if ( known & ( 1 << 1 ) ) {
		return known & ( 1 << 2 ) ? styleChoicesSP_t{ 3, 0 } : styleChoicesSP_t{ 2, 3 };
	}
	if ( known & ( 1 << 2 ) ) {
		return { 1, known & ( 1 << 3 ) ? 0 : 3 };
	}
	// With no known single style the original menu fixes the new style at Fast.
	return known & ( 1 << 3 ) ? styleChoicesSP_t{ 2, 1 } : styleChoicesSP_t{ 1, 0 };
}

constexpr int CurrentFightingStyleSP( int style ) {
	return style == 1 || style == 3 ? style : 2;
}

// G_SetSabersFromCVars and the saber command only try a second
// definition with a one-handed primary. WP_SetSaber teaches the
// requested style before removing a two-handed off-hand hilt.
constexpr bool TryOffhandSP( bool requested, bool twoHanded ) {
	return requested && !twoHanded;
}

constexpr int LearnHiltStyleSP( int known, int style ) {
	return style >= 1 && style <= 7 ? known | ( 1 << style ) : known;
}

constexpr int ReloadBladeMaskSP( int saved, int count ) {
	return count >= 1 && count <= 8 ? saved & ( ( 1 << count ) - 1 ) : 0;
}

constexpr bool DarkSaberColorSP( int alignment, bool enabled ) {
	return alignment == 2 && enabled;
}
} // namespace jkx
