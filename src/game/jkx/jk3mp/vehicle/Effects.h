#pragma once

namespace jkx {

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
