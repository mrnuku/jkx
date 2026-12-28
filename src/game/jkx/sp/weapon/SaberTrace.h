// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// ClientEvents handles ordinary sweeps. During Speed the campaigns move the
// same clock into CG_Player, where wait is rounded down in slowed game time.
constexpr int SaberTraceIntervalSP( bool speed, float timeScale ) {
	return speed && timeScale < 1.0f && timeScale > 0.0f ? int( 50.0f * timeScale ) : 50;
}

// Both hilts use the same pass. Changing Speed must not rescale a deadline
// already armed by the previous pass.
constexpr bool SaberTraceDueSP( int now, int last, int deadline ) {
	return last == now || deadline <= now;
}

constexpr bool SaberTraceKickSP( bool academy, bool speed, float timeScale, bool kicking, bool spinning ) {
	return !academy || !speed || timeScale >= 1.0f || !kicking || spinning;
}

constexpr bool SaberTraceEffectsSP( bool academy, bool speed, float timeScale ) {
	return !academy || SaberTraceIntervalSP( speed, timeScale ) == 50;
}

// WP_SaberDamageEffects keeps the first entry and overwrites the far
// distance for every subsequent crossing of the same model on this ray.
template<class interval_t> constexpr float TraceDepthSP( const interval_t *spans, int count ) {
	return count > 0 ? spans[ count - 1 ].exit - spans[ 0 ].enter : 0.0f;
}

// The radial step advances by twelve units, but the tip uses the original
// eight-unit stepsize. The modifier can go negative. Raven applies the
// weak-cut floor on unarmed enemies before discarding nonpositive damage.
constexpr float TraceTipDamageSP( float step, float length, float oldLength ) {
	const float excess = step - ( length + oldLength ) * 0.5f;
	return excess > 0.0f ? ( 8.0f - excess ) / 8.0f : 1.0f;
}

// G2API_CollisionDetect sorts the collision map by distance. WP_SaberDamageAdd
// retains the first encounter across rays, even when a later swipe changes
// the fraction used for interception. Never re-sort previously admitted bodies.
template<class contact_t> constexpr void OrderTraceRaySP( contact_t *contacts, int first, int count ) {
	for ( int i = first + 1; i < count; ++i ) {
		contact_t hit = contacts[ i ];
		int		  j	  = i;
		while ( j > first && hit.fraction < contacts[ j - 1 ].fraction ) {
			contacts[ j ] = contacts[ j - 1 ];
			--j;
		}
		if ( j != i ) {
			contacts[ j ] = hit;
		}
	}
}

constexpr bool SaberParryFallSP( bool academy, bool superBreak ) {
	return !academy || !superBreak;
}

}
