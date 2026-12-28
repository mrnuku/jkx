// Copyright (C) 2026 JKX
#pragma once

class jkxMount;
class idPhysics_Monster;
class idAngles;

namespace jkx {
struct groundHullJK3MP_t {
	float radius;
	float height;
};

// BG_VehicleAdjustBBoxForOrientation requires all three dimensions, even
// though the ground hull is square and only uses width for its footprint.
constexpr groundHullJK3MP_t GroundHullJK3MP( bool airborneType, float length, float width, float height ) {
	return !airborneType && length > 0.0f && width > 0.0f && height > 0.0f ? groundHullJK3MP_t{ width * 0.5f, height }
																		   : groundHullJK3MP_t{ 0.0f, 0.0f };
}

// BG_VehicleAdjustBBoxForOrientation encloses the nose, tail and wingtips
// at both heights. It never uses the corners of a rotated rectangular box.
constexpr float FighterExtentJK3MP( float forward, float side, float up ) {
	const float nose = forward < 0.0f ? -forward : forward;
	const float wing = side < 0.0f ? -side : side;
	return ( ( nose > wing ? nose : wing ) + ( up < 0.0f ? -up : up ) ) * 0.5f;
}

// WriteCampaignVehicles translates Raven origins down to DEFAULT_MINS_2.
// The flight box stays centered on the original origin even while banked.
constexpr float fighterCenterJK3MP = 24.0f;
void ApplyFighterHullJK3MP( jkxMount &mount, idPhysics_Monster &physics, const idAngles &angles, bool replica = false );
} // namespace jkx
