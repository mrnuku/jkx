// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// CG_DrawClientScore draws both team flags at 32 in Outcast. Maintained
// Academy fits the marker to the normal or interleaved scoreboard row.
constexpr int FlagSideMP( bool academy, bool large ) {
	return academy ? ( large ? 25 : 15 ) : 32;
}

constexpr int FLAG_X_MP = 32;

constexpr bool SiegeHudModelJK3MP( bool playing, bool icons, bool models ) {
	return playing && icons && models;
}
} // namespace jkx
