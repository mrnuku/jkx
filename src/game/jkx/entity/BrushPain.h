// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr int BreakableBrushDebounce( int now, float wait ) {
	return wait == -1.0f ? -1 : static_cast<int>( now + wait );
}

constexpr bool BreakableBrushPain( int now, int deadline ) {
	return deadline >= 0 && deadline <= now;
}

} // namespace jkx
