// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// G_FlyVehicleDestroySurface announces only the first detached part,
// even if a single impact goes on to shear a second section.
constexpr bool PilotCrashVoiceJK3MP( int previous, int removed, bool occupied ) {
	return !previous && removed && occupied;
}

// CG_VehicleEffects compares two speed samples. Boarding and reversing
// directly into forward motion are not a start from rest.
constexpr bool EngineStartsJK3MP( bool wasStopped, float speed ) {
	return wasStopped && speed > 0;
}

constexpr bool EngineLoopJK3MP( int pilotId, bool visible, bool dead, bool sameInstance ) {
	return pilotId != 0 && visible && !dead && sameInstance;
}

// CG_VehicleEffects scales both forward vectors before taking the dot
// product. This is a signed speed test, not an angle in degrees.
constexpr bool VehicleFlyByJK3MP( int now, int last, float speed, float listenerSpeed, float distanceSquared,
								  float facing ) {
	return now > last && now - last > 2000 && speed != 0 && listenerSpeed + speed > 500 &&
		   distanceSquared < 2048.0f * 2048.0f && facing * listenerSpeed * speed < 500;
}

constexpr const char *ShipPartKeyJK3MP( int index ) {
	return index < 2 ? "lwingFX" : index < 4 ? "rwingFX" : "noseFX";
}

// A later snapshot may put the part back. A second loss after that
// transition must emit another destruction burst.
constexpr int DetachedSurfacesJK3MP( int removed, int previous ) {
	return removed & ~previous & 0x7c;
}

// Only the rear damage bits affect the individual engine glows. Heavy
// damage takes priority when a destroyed region sets both bits.
constexpr int ExhaustDrawRangeJK3MP( int flags ) {
	return ( flags & 0x20 ) ? 2 : ( flags & 0x02 ) ? 5 : 0;
}

constexpr bool VehicleExhaustJK3MP( float speed, bool turbo, bool ordinaryFX, bool turboFX ) {
	return speed > 0 && ( turbo ? turboFX : ordinaryFX );
}

constexpr bool VehiclePulseDueJK3MP( int now, int next ) {
	return now >= next || next - now > 50;
}

} // namespace jkx
