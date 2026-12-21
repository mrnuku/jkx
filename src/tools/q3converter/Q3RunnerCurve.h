#pragma once

#include "Q3Entities.h"

namespace q3converter {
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

	void Write( char ( &text )[ 96 ], bool alpha, const float start[ 2 ], const float end[ 2 ] ) const {
		// Native linear envelopes already interpolate the two samples.
		// With no flags Raven holds the start, even for a randomized range.
		const bool constant = start[ 0 ] == start[ 1 ] && start[ 0 ] == end[ 0 ] && end[ 0 ] == end[ 1 ];
		if ( flags == LINEAR || ( !flags && constant ) ) {
			text[ 0 ] = '\0';
			return;
		}
		// Percent of lifetime for clamp and nonlinear, frequency for wave.
		const int first = parm[ 0 ] <= parm[ 1 ] ? 0 : 1;
		idStr::snPrintf( text, sizeof( text ), "%s %d %.9g %.9g\n", alpha ? "ravenAlphaCurve" : "ravenSizeCurve", flags,
						 parm[ first ], parm[ 1 - first ] );
	}
};
} // namespace q3converter
