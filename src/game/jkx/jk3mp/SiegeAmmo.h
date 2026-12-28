// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
struct siegeAmmoPair_t {
	int large;
	int secondary;
};

// Keep both reserves under the same prediction acknowledgement. A normal
// nine-bit lane tops out at 510 because 511 already means unlimited. Siege
// can carry 600 cells, but even double rockets never exceed 50. Use otherwise
// impossible small-pool codes for the carry, including one for unlimited.
constexpr siegeAmmoPair_t PackSiegeAmmo( int large, int secondary ) {
	if ( large >= 511 ) {
		return { large - 511, secondary + 256 };
	}
	return { large == -1 ? 511 : large, secondary == -1 ? 511 : secondary };
}

constexpr siegeAmmoPair_t UnpackSiegeAmmo( int large, int secondary ) {
	if ( large >= 0 && large <= 600 - 511 && secondary >= 255 && secondary <= 50 + 256 ) {
		return { large + 511, secondary - 256 };
	}
	return { large == 511 ? -1 : large, secondary == 511 ? -1 : secondary };
}
} // namespace jkx
