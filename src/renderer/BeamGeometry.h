// Copyright (C) 2026 JKX
#pragma once

namespace beamGeometry {
constexpr int SIDES = 6;

// PerpendicularVector chooses the first axis on ties. The projected
// radius stays fixed in world space when a viewer orbits the beam.
constexpr int PerpendicularAxis( float absX, float absY, float absZ ) {
	return absX <= absY && absX <= absZ ? 0 : absY <= absZ ? 1 : 2;
}

constexpr int Edge( int side ) {
	return 2 * ( side % SIDES );
}
} // namespace beamGeometry
