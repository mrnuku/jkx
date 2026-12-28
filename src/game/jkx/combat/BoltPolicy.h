// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr const char *ContactMarkerJK3( bool hand, bool knee, bool left ) {
	return hand ? "*r_hand" : knee ? "*hips_r_knee" : left ? "*l_leg_foot" : "*r_leg_foot";
}

constexpr bool ValidBoltWeights( int count ) {
	return count >= 1 && count <= 4;
}

constexpr int MAX_BOLT_ENTITIES = 128;

// Both Academy games share the hand and bite ranges. Only the campaign
// has a mutant Rancor and it still bites within the normal radius.
constexpr float BeastRadiusJK3( bool mutant, bool smash, bool bite ) {
	return smash ? ( mutant ? 256.0f : 128.0f ) : bite ? 100.0f : mutant ? 200.0f : 88.0f;
}

enum class beastRange_t {
	Miss,
	Shock,
	Hit
};

// Rancor_Smash includes the rim in the shock wave, but direct damage
// requires a strict half-radius test. Swipes and bites have no outer band.
constexpr beastRange_t BeastRangeJK3( float distanceSq, float radius, bool smash ) {
	if ( distanceSq > radius * radius ) {
		return beastRange_t::Miss;
	}
	return smash && distanceSq >= radius * radius * 0.25f ? beastRange_t::Shock : beastRange_t::Hit;
}

// SP swing excludes either captor. Smash and bite only exclude a Rancor's
// captive. Arena Rancors test the shared EF2_HELD_BY_MONSTER bit instead.
enum class boltHolder_t {
	None,
	Rancor,
	Wampa,
	Other
};

constexpr bool RancorVictimJK3( bool arena, bool swing, bool hidden, boltHolder_t holder ) {
	return arena ? holder == boltHolder_t::None
				 : !hidden && holder != boltHolder_t::Rancor && ( !swing || holder != boltHolder_t::Wampa );
}

} // namespace jkx
