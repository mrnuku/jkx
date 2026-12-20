#pragma once

namespace jkx {

constexpr int BreakableBrushHealth( int health, int flags ) {
	// INVINCIBLE suppresses the default, but an explicit health still wins.
	return health || ( flags & 1 ) ? health : 10;
}

constexpr bool BreakableBrushDamage( int flags, bool saber, bool heavy ) {
	return flags & 16 ? saber : !( flags & 32 ) || heavy;
}

constexpr int BreakableBrushDelay( float seconds ) {
	// Both SP g_spawn field tables parse delay as F_INT before converting
	// to milliseconds. The similarly named pain wait is already in ms.
	return static_cast<int>( seconds ) * 1000;
}

constexpr int BreakableBrushDebounce( int now, float wait ) {
	return wait == -1.0f ? -1 : static_cast<int>( now + wait );
}

constexpr bool BreakableBrushPain( int now, int deadline ) {
	return deadline >= 0 && deadline <= now;
}

constexpr bool StoneChips( int material ) {
	return material == 4 || material == 5 || material == 9;
}

} // namespace jkx
