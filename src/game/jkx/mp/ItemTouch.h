// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// G_TouchTriggers first searches 40 units plus the item's half width
// and one unit of link padding. A placed pack is eight units wide on
// either side, while LaunchItem uses ITEM_RADIUS (15) for a drop.
constexpr bool PlayerTouchesItemMP( float x, float y, float z, bool dropped, bool prediction = false ) {
	// CG_TouchItem checks the snapshot directly, so BG_PlayerTouchesItem
	// gets its full asymmetric reach even for a placed item.
	return x >= ( prediction || dropped ? -50 : -49 ) && x <= 44 && y >= -36 && y <= 36 && z >= -36 && z <= 36;
}
}
