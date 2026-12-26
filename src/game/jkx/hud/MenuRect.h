#pragma once

namespace jkx {
// Raven Rect_ContainsPoint excludes the outline on all four sides.
// Adjacent items must not capture a click on their shared edge.
constexpr bool MenuRect( float x, float y, float left, float top, float width, float height ) {
	return x > left && y > top && x < left + width && y < top + height;
}
}
