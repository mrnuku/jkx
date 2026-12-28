// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// WP_VehWeapSetSolidToOwner ends only the launcher's exemption. Other
// vehicles can run into a stationary missile from its first frame.
constexpr int vehicleMineGraceMS = 3000;

constexpr bool VehicleMineContactMP( bool armed, bool pilot, bool carrier ) {
	return armed || ( !pilot && !carrier );
}

} // namespace jkx
