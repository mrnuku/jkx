// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr int GlassHealth( bool multiplayer, int flags, int authored ) {
	// SP_func_glass in both campaigns only suppresses the default health.
	// An explicit health value can still make an INVINCIBLE pane vulnerable.
	return authored || ( !multiplayer && ( flags & 1 ) ) ? authored : 1;
}

constexpr bool GlassTakesDamage( bool multiplayer, int flags, int health ) {
	return multiplayer ? !( flags & 1 ) : health != 0;
}
} // namespace jkx
