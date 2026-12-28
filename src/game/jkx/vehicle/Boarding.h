// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Native Drive checks orientation first. AddDriver still owns seat occupancy.
constexpr bool CanBoardDriverSeat( int position, bool eligibleDriver, int riderHealth, int vehicleHealth,
								   bool inactive ) {
	return position == 0 && eligibleDriver && riderHealth > 0 && vehicleHealth > 0 && !inactive;
}

constexpr bool ReboardBlockedJK3( bool legacy, bool transfer, int now, int reboardAfter ) {
	return !legacy && !transfer && now < reboardAfter;
}
} // namespace jkx
