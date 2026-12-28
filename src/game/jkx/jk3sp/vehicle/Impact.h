// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr bool ImpactEffectJK3SP( float magnitude, float speed ) {
	return magnitude > 10.0f && speed > 100.0f;
}

// PM_ClientImpact admits vehicles even on the ground. Only the side ram
// runs before DoImpact's separate airborne test.
constexpr bool VehicleContactJK3SP( float speed, float mass ) {
	return speed * ( mass / 10.0f ) >= 100.0f;
}

constexpr float VehicleMagnitudeJK3SP( float speed, float mass, int airborne, bool fragile ) {
	if ( airborne <= 100 ) {
		return 0.0f;
	}
	return speed * mass / 50.0f * ( fragile ? 2.0f : 1.0f );
}

constexpr float VehicleResistanceJK3SP( float toughness, bool uncontrolled, bool player, bool client ) {
	if ( uncontrolled ) {
		return toughness * 0.01f;
	}
	return toughness * ( player ? 1.5f : 1.0f ) * ( client ? 15.0f : 1.0f );
}

constexpr bool TerminalImpactJK3SP( bool empty, bool uncontrolled, float hit, float speed, float normalZ,
									float descent ) {
	return ( empty && hit > 0.9f && speed > 1000.0f ) ||
		   ( uncontrolled && ( hit > 0.5f || normalZ < 0.5f || descent < -50.0f ) );
}

constexpr float VehicleInjuryJK3SP( float magnitude, float force, float toughness, bool architecture, bool mount ) {
	if ( toughness <= 0.0f ) {
		return 0.0f;
	}
	// The separate structural damage check discounts the force spent
	// breaking through an obstacle, then applies vehicle toughness.
	const float damage = ( magnitude / 40.0f - force / ( architecture ? 8.0f : 2.0f ) ) / ( toughness * 1000.0f );
	return architecture || mount ? damage : damage / 10.0f;
}
} // namespace jkx
