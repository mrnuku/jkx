// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// WP_SaberPositionUpdate normalizes velocity for direction, but adds the
// magnitudes of all three components for speed. Limit boost-induced reach.
constexpr float SaberLeadJK3MP( float x, float y, float z, float fps ) {
	const float speed = ( x < 0 ? -x : x ) + ( y < 0 ? -y : y ) + ( z < 0 ? -z : z );
	const float lead  = speed * ( 1.6f / ( fps >= 1 ? fps : 10.0f ) );
	return lead > 70.0f ? 70.0f : lead;
}

// CheckSaberDamage computes the old points too, but both games actually trace
// each short segment back to the current hilt. The first increment is one.
constexpr int SaberReverseReachMP( int sample ) {
	return sample == 0 ? 8 : 1 + 8 * sample;
}

constexpr bool SaberFirstJK3MP( int interpolate, int priority, bool duel ) {
	return interpolate == 1 && priority != 0 && ( priority < 2 || duel );
}

constexpr bool SaberMidpointJK3MP( int interpolate, bool attackOrTransition, float pitch, float yaw ) {
	return interpolate == 1 && attackOrTransition && ( pitch != 0 || yaw != 0 ) && pitch < 180 && yaw < 180;
}

// G_SPSaberDamageTraceLerped keeps this latch across all angular subdivisions.
constexpr bool SaberExtrapolateMP( bool swept, float step, float length, bool &extrapolate ) {
	if ( swept && step + 8.0f >= length ) {
		extrapolate = false;
	}
	return extrapolate;
}

constexpr int SiegeSaberDamageMP( int damage, bool moreDamage ) {
	return moreDamage && damage > 1 ? damage * 2 : damage;
}

constexpr bool SaberFirstHitMP( float at, float victim, float blade ) {
	return at < victim && at < blade;
}

constexpr bool SaberRepeatMP( bool swept, bool hit, bool clash ) {
	return !clash && ( swept || !hit );
}

constexpr int SaberObjectDamageMP( int total, float scale ) {
	// WP_SaberApplyDamage truncates once per victim. G_Damage floors a hit to one.
	const int scaled = int( total * scale );
	return scaled < 1 ? 1 : scaled;
}

constexpr bool StabDownWindowMP( bool knockedDown, bool getUp, bool lockLoss, bool flying, int elapsed,
								 int remaining ) {
	return knockedDown || ( getUp && elapsed < 500 ) || ( lockLoss && remaining < 1000 ) ||
		   ( flying && remaining < 300 );
}

// WP_SaberDamageAdd leaves one of the sixteen slots unused but still
// accepts further contributions to any previously struck victim.
struct saberVictimsMP_t {
	int count		  = 0;
	int numbers[ 15 ] = { };

	constexpr int Add( int number ) {
		for ( int i = 0; i < count; ++i ) {
			if ( numbers[ i ] == number ) {
				return i;
			}
		}
		if ( count == 15 ) {
			return -1;
		}
		numbers[ count ] = number;
		return count++;
	}
};

} // namespace jkx
