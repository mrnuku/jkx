// Copyright (C) 2026 JKX
#pragma once

#include "../../movement/Impact.h"
#include "../../movement/Trajectory.h"

namespace jkx {
// G_BounceObject restarts at hitTime. A slow hit on the ceiling under
// reversed gravity takes the stop branch and discards the frame remainder.
constexpr int ObjectEpochSP( int previous, int now, float fraction, bool stop ) {
	return stop ? now : previous + static_cast<int>( ( now - previous ) * fraction );
}

template<class T>
constexpr T ObjectSweepSP( const T &base, const T &delta, const T &gravity, const T &current, float age ) {
	return ( base - current ) + delta * age + GravityOffset( gravity, age );
}

constexpr bool ObjectFloor( float gravity, float normalZ ) {
	return gravity > 0.0f && normalZ >= 0.7f;
}

constexpr bool ObjectCeilingStop( float gravity, float normalZ, float verticalSpeed ) {
	return gravity < 0.0f && normalZ < -0.7f && verticalSpeed > -40.0f;
}

constexpr bool ObjectImpactContact( float fraction, bool damageable ) {
	// A sweep starting solid can damage its target even when it didn't
	// advance far enough for G_RunObject to play the impact cue.
	return fraction >= 0.0f && fraction < 1.0f && ( fraction || damageable );
}

constexpr float ObjectImpactVerticalSpeed( float delta, float gravity ) {
	// G_GetMassAndVelocityForEnt biases trDelta by a quarter second,
	// independent of the time the object has spent in flight.
	return delta - 0.25f * gravity;
}

struct objectImpactCue_t {
	bool hit;
	bool hurt;
	bool heavy;
	bool kick;
	bool silent;
};

constexpr objectImpactCue_t ObjectImpactCue( gameVariant_t variant, float fraction, bool moved, bool damageable,
											 float mass ) {
	const bool academy = variant == gameVariant_t::JK3SP;
	const bool hit =
		( academy || variant == gameVariant_t::JK2SP ) && moved && ObjectImpactContact( fraction, damageable );
	return { hit, hit && !academy && damageable, hit && academy && mass > 100.0f, hit && academy && damageable,
			 hit && academy && !damageable };
}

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
