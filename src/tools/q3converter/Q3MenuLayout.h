// Copyright (C) 2026 JKX
#pragma once

namespace q3converter {
// Menu_UpdatePosition and Item_SetScreenCoords each contribute a border.
// Keep signed extents for mirrored artwork. Never accumulate screen offsets
// into the original client rectangle on a second layout pass.
inline idVec4 MenuScreenRect( const idVec4 &parent, const idVec4 &client, float parentBorder, float itemBorder ) {
	return idVec4( parent.x + parentBorder + itemBorder + client.x, parent.y + parentBorder + itemBorder + client.y,
				   client.z, client.w );
}
}
