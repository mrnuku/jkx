// Copyright (C) 2026 JKX
#include "src/bse/ParticleMath.h"

static_assert( !openq4::bse::RavenExpired( 4.0f, 4.0f ) && openq4::bse::RavenExpired( 4.001f, 4.0f ) );
static_assert( !openq4::bse::RavenTrailDue( 63.0f, 8.0f ) && openq4::bse::RavenTrailDue( 64.0f, 8.0f ) );
static_assert( !openq4::bse::RavenTrailDue( 0.0f, 8.0f ) );
static_assert( openq4::bse::RavenTrailDue( 0.0f, 0.0f ) && openq4::bse::RavenTrailDue( 9.0f, -3.0f ) );

namespace {
constexpr bool TrailSamplesXL( bool arena ) {
	using openq4::bse::RavenTrailSamples;
	const int rate	= arena ? 12 : 8;
	int		  draws = 0, samples = 0, children = 0;
	const int last = RavenTrailSamples(
		arena, 4 * rate, 8.0f, 1.0f,
		[ & ]( float, float ) {
			return draws++ ? -1.0f : 1.0f;
		},
		[ & ]( int dif ) {
			// A 9-unit first threshold takes two samples. Then the next
			// 7-unit threshold accepts the first sample after the reset.
			if ( ++samples == 4 ) {
				return -1.0f;
			}
			return dif == rate ? 64.0f : 256.0f;
		},
		[ & ] {
			++children;
		} );
	if ( last != 2 * rate || children != 2 || draws != 3 || samples != 4 ) {
		return false;
	}
	// Fresh presentation, no pre-impact catch-up. An explicit zero
	// variance still draws before the child, including the birth tick.
	RavenTrailSamples(
		arena, 0, 8.0f, 0.0f,
		[ & ]( float, float ) {
			return ++draws, 1.0f;
		},
		[ & ]( int dif ) {
			++samples;
			return dif == rate ? 64.0f : 0.0f;
		},
		[ & ] {
			++children;
		} );
	return children == 3 && draws == 5 && samples == 5;
}

static_assert( TrailSamplesXL( false ) && TrailSamplesXL( true ) );

constexpr bool TrailIntervalsXC( bool arena, bool academy ) {
	using namespace openq4::bse;
	const int		rate  = arena ? 12 : 8;
	const int		birth = 8192000;
	RavenTrailClock cursor{ birth, 8192.0f };
	int				draws = 0, emitted = 0;
	float			previous = 0, point = 0;
	const float		range = arena && academy ? 2.0f : 1.0f;
	bool			valid = true;
	for ( int frame = 1; frame <= 2; ++frame ) {
		const int now = birth + frame * rate;
		previous	  = float( ( frame - 1 ) * rate );
		cursor.last += RavenTrailSamples(
			arena, cursor.Elapsed( now, 8192.0f, true ), float( rate ), 2.0f,
			[ & ]( float low, float high ) {
				valid &= low == -range && high == range;
				return ( draws++ & 1 ) ? low : high;
			},
			[ & ]( int dif ) {
				point		   = previous;
				float velocity = 1000;
				RavenLateMotion( point, velocity, 0, dif );
				return ( point - previous ) * ( point - previous );
			},
			[ & ] {
				const float expected = float( ( frame + 1 ) * rate ) + rate * rate * 0.002f;
				valid &= point > expected - 0.001f && point < expected + 0.001f;
				previous = point;
				++emitted;
			},
			academy && arena );
		if ( cursor.last != now ) {
			return false;
		}
	}
	const int bounce = birth + 3 * rate;
	return valid && draws == 4 && emitted == 2 && cursor.Elapsed( bounce, 8192.25f, true ) == -1 &&
		   cursor.Elapsed( bounce + rate, 8192.25f, false ) == -1 &&
		   cursor.Elapsed( bounce + 2 * rate, 8192.25f, true ) == rate;
}

static_assert( TrailIntervalsXC( false, false ) && TrailIntervalsXC( false, true ) && TrailIntervalsXC( true, false ) &&
			   TrailIntervalsXC( true, true ) );

constexpr bool TrailLimitXC( bool arena ) {
	int		  draws = 0, children = 0;
	const int last = openq4::bse::RavenTrailSamples(
		arena, 5000, 0, 0,
		[ & ]( float, float ) {
			return ++draws, 0.0f;
		},
		[]( int ) {
			return 1.0f;
		},
		[ & ] {
			++children;
		} );
	return last == ( arena ? 12 : 8 ) * 255 && children == 256 && draws == 257;
}

static_assert( TrailLimitXC( false ) && TrailLimitXC( true ) );

constexpr bool EmitterStepXL( float damping, float afterRest ) {
	float rate = 40.0f;
	using openq4::bse::EmitterSpinStep;
	return EmitterSpinStep( rate, 100, false, damping ) == 40.0f && EmitterSpinStep( rate, 0, true, damping ) == 0.0f &&
		   EmitterSpinStep( rate, 100, true, damping ) == afterRest && rate == afterRest;
}

static_assert( EmitterStepXL( 0.6f, 24.0f ) && EmitterStepXL( 0.7f, 28.0f ) );

constexpr bool SeparateChunksXL( ) {
	int		   births = 0;
	const auto draw	  = [ &births ]( int first, int last ) {
		return births++ == 0 ? first : last;
	};
	using openq4::bse::ParticleMaterialIndex;
	return ParticleMaterialIndex( 2, draw ) == 0 && ParticleMaterialIndex( 2, draw ) == 1 && births == 2;
}

static_assert( SeparateChunksXL( ) );

constexpr bool GrateEmitterXL( ) {
	constexpr int meshes[] = { 3, 0, 3 };
	int			  draws	   = 0;
	const auto	  choose   = [ &draws, &meshes ]( int first, int last ) {
		return first == 0 && last == 3 ? meshes[ draws++ ] : -1;
	};
	// One grate burst, three independent choices, replacement allowed.
	for ( int i = 0; i < openq4::bse::RavenBurstCount( 3, false ); ++i ) {
		if ( openq4::bse::ParticleMaterialIndex( 4, choose ) != meshes[ i ] ) {
			return false;
		}
	}
	return draws == 3;
}

static_assert( GrateEmitterXL( ) );

constexpr bool SprayPulseXL( ) {
	using openq4::bse::RavenPulse;
	// Fixed counts consume no draw. The green spray's sampled [0, .8]
	// sound is audible from .5, so three eighths of pulses admit it.
	return RavenPulse( 1, 1, nullptr ) && !RavenPulse( 0, 0, nullptr ) &&
		   !RavenPulse( 0, .8f,
						[]( float, float ) {
							return .499f;
						} ) &&
		   RavenPulse( 0, .8f, []( float, float high ) {
			   return high * .625f;
		   } );
}

static_assert( SprayPulseXL( ) );

constexpr bool CylinderViewXL( ) {
	using namespace openq4::bse;
	int		   stamp  = -1;
	int		   draws  = 0;
	const auto sample = [ &draws ]( float first, float last ) {
		return draws++ ? last : first;
	};
	const float radius = CylinderNearScale( .9f, 1, 200, stamp, 1, sample );
	return radius == 1 && CylinderNearScale( .9f, 1, 200, stamp, radius, sample ) == radius &&
		   CylinderNearScale( .9f, 1, 201, stamp, radius, sample ) == .9f &&
		   CylinderNearScale( 1, 1, 202, stamp, 1, sample ) == 1 && draws == 2 && ValidCylinder( .9f, 1, 0 ) &&
		   ValidCylinder( 1, 1, 16 ) && !ValidCylinder( 0, 1, 16 ) && !ValidCylinder( 1, 2, 0 ) &&
		   !RavenSpriteVisible( -1, 200, 16 ) && !RavenSpriteVisible( 0, 15, 16 ) && RavenSpriteVisible( 0, 16, 16 );
}

static_assert( CylinderViewXL( ) );

constexpr bool CylinderTraceXL( ) {
	using namespace openq4::bse;
	int		   stamp  = -1;
	int		   calls  = 0;
	const auto sample = [ &calls ]( float distance ) {
		return calls++ ? distance : 0.0f;
	};
	return CylinderTraceLength( false, 40, stamp, -1, sample ) == -1 && calls == 0 &&
		   CylinderTraceLength( true, 40, stamp, -1, sample ) == 0 &&
		   CylinderTraceLength( true, 40, stamp, 0, sample ) == 0 &&
		   CylinderTraceLength( true, 41, stamp, 0, sample ) == 16384 && calls == 2;
}

static_assert( CylinderTraceXL( ) );

constexpr bool CylinderAxisXL( ) {
	// A quarter turn places the original cylinder axis along local Y.
	float		axis[ 3 ][ 3 ] = { { 0, 1, 0 }, { -1, 0, 0 }, { 0, 0, 1 } };
	const float size[]		   = { 486, 1, 1 };
	openq4::bse::ScaleCylinderAxes( axis, size );
	return axis[ 0 ][ 1 ] == 486 && axis[ 1 ][ 0 ] == -1 && axis[ 2 ][ 2 ] == 1;
}

static_assert( CylinderAxisXL( ) );

constexpr bool RepeatedBounceXL( ) {
	using namespace openq4::bse;
	float elasticity = .5f;
	return BounceElasticity( IMPACT_NATIVE, elasticity ) == .5f &&
		   BounceElasticity( IMPACT_CAMPAIGN, elasticity ) == .5f &&
		   BounceElasticity( IMPACT_SOLID, elasticity ) == .5f && BounceElasticity( IMPACT_DECAY, elasticity ) == .5f &&
		   BounceElasticity( IMPACT_DECAY, elasticity ) == .25f && elasticity == .125f &&
		   RestAfterImpact( IMPACT_SOLID, .1f, 3.9f, 150 ) && !RestAfterImpact( IMPACT_DECAY, .1f, 3.9f, 150 ) &&
		   !RestAfterImpact( IMPACT_DECAY, 1, 0, 100 ) && RestAfterImpact( IMPACT_DECAY, 0, 9.9f, 99 );
}

static_assert( RepeatedBounceXL( ) );
}

static_assert( openq4::bse::RavenSheetMaterials( 7, openq4::bse::RAVEN_SINGLE_ADDITIVE ) == 7 );
static_assert( openq4::bse::RavenSheetMaterials( 8, 0 ) == 8 );
static_assert( openq4::bse::RavenSheetMaterials( 7, 6 ) == 14 );
static_assert( openq4::bse::SampleRavenSheet( 0, 7, 6, 1.0f ).first == 6 );
static_assert( openq4::bse::SampleRavenSheet( 0, 7, 6, 1.0f ).next == -1 );
static_assert( openq4::bse::SampleRavenSheet( 0, 7, 6, 1.3f ).first == -1 );
static_assert( openq4::bse::SampleRavenSheet( 0, 7, 7, 0.5f ).first == 3 );
static_assert( openq4::bse::SampleRavenSheet( 0, 7, 7, 0.5f ).weight == 128 );
static_assert( openq4::bse::SampleRavenSheet( 1, 7, 9, 0.5f ).next == 12 );
static_assert( openq4::bse::SampleRavenSheet( 0, 7, 7, 0.95f ).next == -1 );
static_assert( openq4::bse::SampleRavenSheet( 1, 7, 9, 0.8f ).first == -1 );
static_assert( openq4::bse::SampleRavenSheet( 0, 7, 7, -0.01f ).first == -1 );
static_assert( openq4::bse::SampleRavenSheet( 0, 8, 3, 0.5f, true ).weight == 128 );
static_assert( openq4::bse::SampleRavenSheet( 0, 8, 3, 2.2f, true ).next == 7 );
static_assert( openq4::bse::SampleRavenSheet( 0, 8, 3, 2.9f, true ).first == 7 );
static_assert( openq4::bse::SampleRavenSheet( 0, 8, 3, 2.9f, true ).next == -1 );
