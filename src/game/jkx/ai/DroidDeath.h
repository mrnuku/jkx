// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr int MouseDeathOffset( ) {
	return -20;
}

// DeathFX measures vertical offsets from currentOrigin, not the hull
// center. Both campaigns and Academy MP use the same ground droid offsets.
constexpr int DroidDeathOffset( bool gonk ) {
	return gonk ? -5 : -10;
}

constexpr int ProbeDeathOffset( ) {
	return 50;
}

// Mark I starts ten units to the right, then takes two successive
// twenty-unit steps left. Mark II and the interrogator use only the centre.
constexpr int MarkDeathRight( int index ) {
	return 10 - 20 * index;
}

constexpr int HeavyDroidDeathOffset( ) {
	return -15;
}
}
