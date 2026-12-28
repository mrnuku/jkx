// Copyright (C) 2026 JKX
#include "src/bse/ParticleMath.h"

namespace {
constexpr bool EffectMaterialBirthsXL( ) {
	int		   calls = 0;
	const auto draw	 = [ &calls ]( int first, int last ) {
		return calls++ == 0 ? last : first;
	};
	using openq4::bse::ParticleMaterialIndex;
	// Single-material stages leave the next Galak line draw untouched.
	if ( ParticleMaterialIndex( 1, draw ) != 0 || calls ) {
		return false;
	}
	const int first	 = ParticleMaterialIndex( 2, draw );
	const int second = ParticleMaterialIndex( 2, draw );
	return first == 1 && second == 0 && calls == 2;
}

static_assert( EffectMaterialBirthsXL( ) );

// Siege death effects are dispatched once. The console's five orange
// glows own their delays and shader choices independently of the smoke.
constexpr bool SiegeConsoleBirthsXL( ) {
	int		   calls = 0;
	const auto draw	 = [ &calls ]( int first, int last ) {
		return calls++ & 1 ? last : first;
	};
	for ( int i = 0; i < 5; ++i ) {
		if ( openq4::bse::ParticleMaterialIndex( 2, draw ) != i % 2 ||
			 openq4::bse::ParticleMaterialIndex( 1, draw ) != 0 ) {
			return false;
		}
	}
	return calls == 5 && openq4::bse::RavenDelayMsec( 150, 2, 5, false, 0.5f ) == 75 &&
		   openq4::bse::RavenDelayMsec( 250, 7, 8, true, 0 ) == 218;
}

static_assert( SiegeConsoleBirthsXL( ) );
static_assert( openq4::bse::ParticleMaterialIndex( 4, []( int, int last ) {
				   return last;
			   } ) == 3 );
}

static_assert( openq4::bse::RestAfterImpactSP( 0.01f, 3.99f ) );
static_assert( !openq4::bse::RestAfterImpactSP( 1.0f, 4.0f ) );
static_assert( !openq4::bse::RestAfterImpactSP( 0.0f, -10.0f ) );
static_assert( openq4::bse::ImpactAccelerationStepSP( 0.016f, 0.25f ) == 0.004f );
