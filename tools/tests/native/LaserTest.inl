#include "src/game/jkx/entity/LaserPolicy.h"

static_assert( jkx::LASER_RANGE == 2048.0f );
static_assert( jkx::LaserDamage( 0 ) == 1 );
static_assert( jkx::LaserDamage( 5 ) == 5 );
static_assert( jkx::LaserDamage( -1 ) == -1 );
static_assert( !jkx::LaserHit( 0.1f, 0, 1022 ) );
static_assert( jkx::LaserHit( 0.0f, 1, 1022 ) );
static_assert( jkx::LaserHit( 0.5f, 1021, 1022 ) );
static_assert( !jkx::LaserHit( 0.5f, 1022, 1022 ) );
static_assert( !jkx::LaserHit( 1.0f, 1, 1022 ) );
