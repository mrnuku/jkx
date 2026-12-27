#include "src/bse/ParticleMath.h"

static_assert( !openq4::bse::RavenExpired( 4.0f, 4.0f ) && openq4::bse::RavenExpired( 4.001f, 4.0f ) );
static_assert( !openq4::bse::RavenTrailDue( 63.0f, 8.0f ) && openq4::bse::RavenTrailDue( 64.0f, 8.0f ) );
static_assert( !openq4::bse::RavenTrailDue( 0.0f, 8.0f ) );

namespace {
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
}
