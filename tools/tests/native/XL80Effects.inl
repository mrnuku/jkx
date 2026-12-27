#include "src/bse/ParticleMath.h"

static_assert( openq4::bse::RavenBurstCount( 3.49f, true ) == 3 );
static_assert( openq4::bse::RavenBurstCount( 3.5f, true ) == 4 );
static_assert( openq4::bse::RavenBurstCount( 3.5f, false ) == 3 );
static_assert( openq4::bse::RavenDelayMsec( 1000, 0, 0, true, 0.5f ) == 0 );
static_assert( openq4::bse::RavenDelayMsec( 1000, 0, 3, true, 0.5f ) == 0 );
static_assert( openq4::bse::RavenDelayMsec( 1000, 1, 3, true, 0.5f ) == 333 );
static_assert( openq4::bse::RavenDelayMsec( 1000, 2, 3, true, 0.5f ) == 666 );
static_assert( openq4::bse::RavenDelayMsec( 35, 0, 3, false, 0.5f ) == 17 );
static_assert( openq4::bse::RavenDelayMsec( 35, 1, 3, false, 0.25f ) == 8 );
