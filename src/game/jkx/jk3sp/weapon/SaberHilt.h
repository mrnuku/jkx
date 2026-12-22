#pragma once

namespace jkx {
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
