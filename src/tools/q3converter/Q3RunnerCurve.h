// Copyright (C) 2026 JKX
#pragma once

#include "Q3Entities.h"

namespace q3converter {
// TraceImpactFx without org2fromTrace does not dispatch a child. The
// reverse line of Academy's paired bolts uses exactly that combination.
constexpr bool RunnerTraceChild( bool traceEnd, bool traceImpact ) {
	return traceEnd && traceImpact;
}

constexpr const char *RunnerMotionDomain( bool absoluteVelocity, bool absoluteAccel ) {
	if ( absoluteVelocity ) {
		return absoluteAccel ? "ravenWorldMotion " : "ravenWorldVelocity ";
	}
	return absoluteAccel ? "ravenWorldAccel " : "";
}

// waterspray has three mist stages followed by three tails. Only
// the initial pour spawns steam, independently of the two residual tails.
constexpr bool RunnerWaterSprayStage( int index, bool tail, bool physics, bool impactKills ) {
	return index >= 0 && index < 6 && tail == ( index >= 3 ) && physics == ( index == 3 ) &&
		   impactKills == ( index == 3 );
}

// CLight has a single radius. Keep both samples spherical and leave
// brightness at white when only an alpha curve was authored.
inline void WriteLightEndpoint( char ( &output )[ 384 ], float minimum, float maximum, const float *tint ) {
	char size[ 192 ];
	if ( minimum == maximum ) {
		idStr::snPrintf( size, sizeof( size ), "size { point %g,%g,%g } ", minimum, minimum, minimum );
	} else {
		idStr::snPrintf( size, sizeof( size ), "size { line %g,%g,%g,%g,%g,%g } ", minimum, minimum, minimum, maximum,
						 maximum, maximum );
	}
	if ( tint ) {
		idStr::snPrintf( output, sizeof( output ), "%stint { line %g,%g,%g,%g,%g,%g } ", size, tint[ 0 ], tint[ 1 ],
						 tint[ 2 ], tint[ 3 ], tint[ 4 ], tint[ 5 ] );
	} else {
		idStr::snPrintf( output, sizeof( output ), "%stint { point 1,1,1 } ", size );
	}
}

// CParticle combines a linear bias with one parameter mode. In Raven's
// original two-bit field the union of nonlinear and wave is clamp.
struct runnerCurve_t {
	enum {
		LINEAR	  = 1,
		NONLINEAR = 2,
		CLAMPED	  = 4,
		WAVE	  = 8,
		RANDOMIZE = 16
	};

	int	  flags		= 0;
	float parm[ 2 ] = { };

	void AddFlag( const char *flag ) {
		if ( !idStr::Icmp( flag, "linear" ) ) {
			flags |= LINEAR;
		} else if ( !idStr::Icmp( flag, "random" ) ) {
			flags |= RANDOMIZE;
		} else if ( !idStr::Icmp( flag, "nonlinear" ) ) {
			flags |= NONLINEAR;
		} else if ( !idStr::Icmp( flag, "wave" ) ) {
			flags |= WAVE;
		} else if ( !idStr::Icmp( flag, "clamp" ) ) {
			flags |= CLAMPED;
		}
		if ( ( flags & CLAMPED ) || ( ( flags & NONLINEAR ) && ( flags & WAVE ) ) ) {
			flags = ( flags & ~( NONLINEAR | WAVE ) ) | CLAMPED;
		}
	}

	void WriteDirective( char ( &text )[ 96 ], const char *name, bool constant, bool clampBeforeFade = false ) const {
		// Native linear envelopes already interpolate the two samples.
		// With no flags Raven holds the start, even for a randomized range.
		if ( !clampBeforeFade && ( flags == LINEAR || ( !flags && constant ) ) ) {
			text[ 0 ] = '\0';
			return;
		}
		// Percent of lifetime for clamp and nonlinear, frequency for wave.
		const int first = parm[ 0 ] <= parm[ 1 ] ? 0 : 1;
		// Academy MP packs RGB before UpdateAlpha applies the additive fade.
		idStr::snPrintf( text, sizeof( text ), "%s %d %.9g %.9g\n", name, flags | ( clampBeforeFade ? 32 : 0 ),
						 parm[ first ], parm[ 1 - first ] );
	}

	void Write( char ( &text )[ 96 ], bool alpha, const float start[ 2 ], const float end[ 2 ] ) const {
		const bool constant = start[ 0 ] == start[ 1 ] && start[ 0 ] == end[ 0 ] && end[ 0 ] == end[ 1 ];
		WriteDirective( text, alpha ? "ravenAlphaCurve" : "ravenSizeCurve", constant );
	}

	void WriteRGB( char ( &text )[ 96 ], const float start[ 6 ], const float end[ 6 ],
				   bool clampBeforeFade = false ) const {
		// UpdateRGB uses a single time bias for all three color components.
		bool constant = true;
		for ( int i = 0; i < 3; ++i ) {
			if ( start[ i ] != start[ i + 3 ] || start[ i ] != end[ i ] || start[ i ] != end[ i + 3 ] ) {
				constant = false;
				break;
			}
		}
		WriteDirective( text, "ravenRGBCurve", constant, clampBeforeFade );
	}
};
} // namespace q3converter
