// Copyright (C) 2026 JKX
#pragma once

namespace openq4::bse {

// rvCameraPortalSky owns view -1. Positive view IDs also identify weapons,
// which retain ordinary view-independent service.
constexpr bool EffectPass( int allow, int suppress, bool portal ) {
	return portal ? suppress != -1 : allow != -1;
}

// Raven compares integer millisecond stamps. Adding a delay in seconds can
// otherwise put a birth a fraction of a millisecond beyond its own frame.
constexpr bool BirthDue( float now, float start ) {
	return int( now * 1000.0f + 0.5f ) >= int( start * 1000.0f + 0.5f );
}

// CFxScheduler pushes delayed primitives to the front. Immediate births
// consume their random draws in author order before that list is drained.
template<class Segments, class Effect>
constexpr void ServiceSegments( Segments &segments, Effect *effect, float owner, float presentation, bool spawn ) {
	int last = -1;
	for ( int i = 0; i < segments.Num( ); ++i ) {
		if ( segments[ i ].DeferredCall( effect ) ) {
			last = i;
			continue;
		}
		segments[ i ].Check( effect, owner, presentation, spawn );
		if ( segments[ i ].HasScheduledParticles( ) ) {
			last = i;
		}
	}
	for ( int i = last; i >= 0; --i ) {
		if ( segments[ i ].DeferredCall( effect ) ) {
			segments[ i ].Check( effect, owner, presentation, spawn );
		}
		if ( segments[ i ].HasScheduledParticles( ) ) {
			segments[ i ].AdmitScheduledParticles( effect, segments[ i ].GetSegmentTemplate( ), presentation );
		}
	}
}

}
