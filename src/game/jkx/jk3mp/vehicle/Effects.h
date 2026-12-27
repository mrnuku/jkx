#pragma once

namespace jkx {

// CG_VehicleEffects compares two speed samples. Boarding and reversing
// directly into forward motion are not a start from rest.
constexpr bool EngineStartsJK3MP( bool wasStopped, float speed ) {
	return wasStopped && speed > 0;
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
