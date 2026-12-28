// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CG_DrawInvenSelect consumes an owned slot before testing selectability.
// Hidden items use the side's budget without advancing the draw position.
constexpr int InventorySideJK3MP( int count, int center, unsigned hidden, bool right ) {
	if ( count < 2 || count > 11 || center < 0 || center >= count ) {
		return 0;
	}
	const int others  = count > 6 ? 6 : count - 1;
	const int limit	  = right ? others - others / 2 : others / 2;
	int		  visible = 0;
	for ( int i = 1; i <= limit; ++i ) {
		const int index = ( count + center + ( right ? i : -i ) ) % count;
		if ( !( hidden & ( 1u << index ) ) ) {
			++visible;
		}
	}
	return visible;
}
} // namespace jkx
