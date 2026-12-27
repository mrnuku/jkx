#include "src/bse/ParticleMath.h"

static_assert( openq4::bse::RavenAlphaByte( 0.5f ) == 127 );
static_assert( openq4::bse::SpriteChannelJK3MP( 1.5f, 255, true ) == 254 );
static_assert( openq4::bse::SpriteChannelJK3MP( 0.5f, 127, true ) == 63 );
static_assert( openq4::bse::SpriteChannelJK3MP( 0.5f, 127, false ) == 128 );
static_assert( openq4::bse::SpriteChannelJK3MP( -1.0f, 127, false ) == 0 );

static_assert( !openq4::bse::RavenVisible( 0.999f, 1.0f, 2.0f ) );
static_assert( openq4::bse::RavenVisible( 1.0f, 1.0f, 2.0f ) );
static_assert( openq4::bse::RavenVisible( 2.0f, 1.0f, 2.0f ) );
static_assert( !openq4::bse::RavenVisible( 2.001f, 1.0f, 2.0f ) );

// Scepter impact can leave no scorch. Slam can leave two.
static_assert( openq4::bse::RavenBurstCount( 0.49f, true ) == 0 );
static_assert( openq4::bse::RavenBurstCount( 0.5f, true ) == 1 );
static_assert( openq4::bse::RavenBurstCount( 1.49f, true ) == 1 );
static_assert( openq4::bse::RavenBurstCount( 1.5f, true ) == 2 );

static_assert( openq4::bse::RavenBurstCount( 3.49f, true ) == 3 );
static_assert( openq4::bse::RavenBurstCount( 3.5f, true ) == 4 );
static_assert( openq4::bse::RavenBurstCount( 3.5f, false ) == 3 );
static_assert( openq4::bse::RavenDelayMsec( 1000, 0, 0, true, 0.5f ) == 0 );
static_assert( openq4::bse::RavenDelayMsec( 1000, 0, 3, true, 0.5f ) == 0 );
static_assert( openq4::bse::RavenDelayMsec( 1000, 1, 3, true, 0.5f ) == 333 );
static_assert( openq4::bse::RavenDelayMsec( 1000, 2, 3, true, 0.5f ) == 666 );
static_assert( openq4::bse::RavenDelayMsec( 35, 0, 3, false, 0.5f ) == 17 );
static_assert( openq4::bse::RavenDelayMsec( 35, 1, 3, false, 0.25f ) == 8 );
