#pragma once

namespace jkx {
// DeathFX measures vertical offsets from currentOrigin, not the hull
// center. Both campaigns and Academy MP use the same ground droid offsets.
constexpr int DroidDeathOffset( bool gonk ) {
	return gonk ? -5 : -10;
}
}
