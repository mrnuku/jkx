// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Keep the original one-byte state and vector payload. A downed hilt
// is rendered by the detached missile's own snapshot, never by both.
constexpr int flightBytesJK3MP	= 1 + 4 + 7 * 4;
constexpr int flightReturnJK3MP = 4;
constexpr int flightDownJK3MP	= 8;

// Hilt render handles are independent of the NPC's own model handle.
constexpr bool ShowHiltsJK3MP( bool hasViewerInArena, bool stale, bool dead, bool hidden, bool hasSaber ) {
	return hasViewerInArena && !stale && !dead && !hidden && hasSaber;
}

// CG_AddSaberBlade consults the blade only when the entire packed override
// is zero. A missing hand in a nonzero pair decodes to -1 (CG_DoSaber blue).
constexpr const char *NPCBladeColorJK3MP( int slot, const char *first, const char *second, const char *blade ) {
	if ( !*first && !*second ) {
		return blade;
	}
	const char *color = slot ? second : first;
	return *color ? color : "blue";
}

constexpr int HiltStateJK3MP( int rank, bool returning, bool down ) {
	return rank ? rank | ( down ? flightDownJK3MP : returning ? flightReturnJK3MP : 0 ) : 0;
}

constexpr bool ValidFlightEventJK3MP( int state, int bytes ) {
	return state == 0 ? bytes == 1 : state > 0 && state < 12 && ( state & 3 ) && bytes == flightBytesJK3MP;
}
}
