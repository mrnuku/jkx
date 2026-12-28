// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// UI_MouseEvent allows the cursor on the far edge of the virtual screen.
// The outline itself must not select an item that ends at 640 or 480.
// Clamp before adding so a large console delta cannot wrap the position.
constexpr int MenuCursor( int position, int delta, int extent ) {
	position = position < 0 ? 0 : position > extent ? extent : position;
	if ( delta < -position ) {
		return 0;
	}
	return delta > extent - position ? extent : position + delta;
}

// Raven Rect_ContainsPoint excludes the outline on all four sides.
// Adjacent items must not capture a click on their shared edge.
constexpr bool MenuRect( float x, float y, float left, float top, float width, float height ) {
	return x > left && y > top && x < left + width && y < top + height;
}

constexpr bool MenuDismiss( bool outsideClick, bool popup, float x, float y, float left, float top, float width,
							float height ) {
	return outsideClick && !popup && !MenuRect( x, y, left, top, width, height );
}
}
