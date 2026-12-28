// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr int SHOOTER_LINK_DELAY_MP = 500;

constexpr float ShooterDeviation( float degrees ) {
	return degrees ? degrees : 1.0f;
}

constexpr int ShooterVertical( float pitch, float yaw, float roll ) {
	// G_SetMovedir treats only the exact (0 -1 0) and (0 -2 0) triples specially.
	return pitch || roll ? 0 : yaw == -1.0f ? 1 : yaw == -2.0f ? -1 : 0;
}

constexpr int ShooterAxis( float absX, float absY, float absZ ) {
	// PerpendicularVector starts with the least-aligned axis, taking the
	// first on ties. The two independent spread draws use that basis in order.
	return absX <= absY && absX <= absZ ? 0 : absY <= absZ ? 1 : 2;
}

} // namespace jkx
