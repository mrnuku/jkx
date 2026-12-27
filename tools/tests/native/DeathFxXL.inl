#include "src/bse/ParticleMath.h"

static_assert( !openq4::bse::RavenExpired( 4.0f, 4.0f ) && openq4::bse::RavenExpired( 4.001f, 4.0f ) );
static_assert( !openq4::bse::RavenTrailDue( 63.0f, 8.0f ) && openq4::bse::RavenTrailDue( 64.0f, 8.0f ) );
static_assert( !openq4::bse::RavenTrailDue( 0.0f, 8.0f ) );
