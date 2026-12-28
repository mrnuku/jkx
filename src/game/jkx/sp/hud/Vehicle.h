// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// A protected gun displays its user's health. Academy always uses that
// user's maximum, even for an exposed chair with a larger health pool.
constexpr int EmplacedMaximumSP( bool academy, bool vulnerable, int player, int gun ) {
	return academy || !vulnerable ? player : gun;
}

constexpr bool VehicleFlashSP( int now, int turboUntil, int nextFlash ) {
	return now <= turboUntil && nextFlash < now;
}

constexpr float VehicleArmorSP( int configured, int remaining ) {
	return configured > 0 && remaining > 0 ? float( configured ) / remaining : 0.f;
}
} // namespace jkx
