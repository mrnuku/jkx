#pragma once

namespace jkx {
// Raven's FX_BryarProjectileThink and FX_BlasterProjectileThink use the
// snapshot trajectory when velocity disappears. Q4 keeps the launch or
// reflection heading on the projectile's forward axis.
inline idVec3 BoltFlightDirection( idVec3 forward, const idVec3 &trajectory ) {
	if ( !forward.LengthSqr( ) ) {
		forward = trajectory;
		if ( !forward.LengthSqr( ) ) {
			forward.z = 1.0f;
		}
	}
	forward.Normalize( );
	return forward;
}
} // namespace jkx
