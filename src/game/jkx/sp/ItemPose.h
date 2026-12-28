// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// CG_AddPacketEntities supplies one absolute yaw to every holocron.
// Only the vertical phase varies between entity slots.
constexpr float HolocronYawSP( int now ) {
	return float( now & 2047 ) * ( 360.0f / 2048.0f );
}

constexpr float HolocronPhaseSP( int now, int slot ) {
	return ( float( now ) + 1000.0f ) * ( 0.005f + float( slot ) * 0.00001f );
}

constexpr float HolocronHeightSP( float cosine ) {
	return 12.0f + 3.0f * cosine;
}

constexpr float LockerPitchSP( int flags, bool rack, bool holocron ) {
	// GunRackAddItem already baked the tilt and jitter into the rack pose.
	return ( flags & 16 ) && !rack && !holocron ? -75.0f : 0.0f;
}

constexpr bool SaberPickupGlowSP( bool academy, int flags, bool saber, bool icon ) {
	return saber && !icon && !( academy && ( flags & 64 ) );
}

constexpr float SaberPickupPulseSP( float sine ) {
	return 0.2f + 0.08f * sine;
}

constexpr float SaberPickupRadiusSP( float pulse ) {
	return 180.0f + pulse * 350.0f;
}
} // namespace jkx
