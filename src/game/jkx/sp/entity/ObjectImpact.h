#pragma once

#include "../../movement/Impact.h"

namespace jkx {
constexpr float ObjectMass( bool academy, float mass, float boundsLength ) {
	return academy && mass != 0.0f ? mass : boundsLength;
}

constexpr float ObjectMagnitude( float speed, float mass, bool fragile ) {
	const float impactMass = !mass ? 1.0f : mass <= 10.0f ? 10.0f : mass;
	const float magnitude  = speed * impactMass / 50.0f;
	return fragile ? magnitude * 2.0f : magnitude;
}

constexpr int ObjectImpactDamage( float force, bool player, bool recentPuller ) {
	return recentPuller || force < ( player ? 10.0f : 1.0f ) ? 0 : int( force );
}

constexpr int ObjectImpactInjury( gameVariant_t variant, float magnitude, int health, float force, bool architecture ) {
	// Raven uses health as structural integrity. Breaking architecture in
	// Academy absorbs less of the object's own impact than breaking glass.
	if ( magnitude < 100.0f + health && magnitude < 700.0f ) {
		return 0;
	}
	magnitude /= 40.0f;
	magnitude -= force / ( variant == gameVariant_t::JK3SP && architecture ? 8.0f : 2.0f );
	return magnitude >= 1.0f ? int( magnitude / 2.0f ) : 0;
}

constexpr float ObjectBounceFactor( float mass ) {
	return mass > 60.0f ? 60.0f / mass : 1.0f;
}
}
