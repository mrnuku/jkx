#pragma once

namespace jkx {

// G_TouchTriggers first searches 40 units plus the item's half width
// and one unit of link padding. A placed pack is eight units wide on
// either side, while LaunchItem uses ITEM_RADIUS (15) for a drop.
constexpr bool PlayerTouchesItemMP( float x, float y, float z, bool dropped ) {
	// BG_PlayerTouchesItem deliberately ignores crouch height. The X
	// limits are asymmetric in world space, independent of facing.
	return x >= ( dropped ? -50 : -49 ) && x <= 44 && y >= -36 && y <= 36 && z >= -36 && z <= 36;
}

}
