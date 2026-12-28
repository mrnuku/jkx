// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// All four clients copy cp into a 1024-byte slot. Preserve the final
// whole UTF-8 glyph if the translated message is longer than the slot.
constexpr int CenterTextBytes( const char *text, int capacity = 1024 ) {
	int n = 0;
	while ( n + 1 < capacity && text[ n ] ) {
		++n;
	}
	while ( n && ( text[ n ] & 0xc0 ) == 0x80 ) {
		--n;
	}
	return n;
}
}
