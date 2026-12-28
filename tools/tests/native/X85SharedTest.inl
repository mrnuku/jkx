// Copyright (C) 2026 JKX
#include "src/game/jkx/combat/BoltPolicy.h"
#include "src/game/jkx/jk3/combat/BoltPolicy.h"

static_assert( jkx::MAX_BOLT_ENTITIES == 128 );
static_assert( jkx::BeastRadiusJK3( false, false, false ) == 88 );
static_assert( jkx::BeastRadiusJK3( true, false, false ) == 200 );
static_assert( jkx::BeastRadiusJK3( false, false, true ) == 100 );
static_assert( jkx::BeastRadiusJK3( true, false, true ) == 100 );
static_assert( jkx::BeastRadiusJK3( false, true, false ) == 128 );
static_assert( jkx::BeastRadiusJK3( true, true, false ) == 256 );

// Candidates near a corner of the query box still miss the sphere.
static_assert( jkx::BeastRangeJK3( 88 * 88, 88, false ) == jkx::beastRange_t::Hit );
static_assert( jkx::BeastRangeJK3( 88 * 88 + 1, 88, false ) == jkx::beastRange_t::Miss );
static_assert( jkx::BeastRangeJK3( 100 * 100, 100, false ) == jkx::beastRange_t::Hit );
static_assert( jkx::BeastRangeJK3( 100 * 100 * 2, 100, false ) == jkx::beastRange_t::Miss );
static_assert( jkx::BeastRangeJK3( 64 * 64 - 1, 128, true ) == jkx::beastRange_t::Hit );
static_assert( jkx::BeastRangeJK3( 64 * 64, 128, true ) == jkx::beastRange_t::Shock );
static_assert( jkx::BeastRangeJK3( 128 * 128, 128, true ) == jkx::beastRange_t::Shock );
static_assert( jkx::BeastRangeJK3( 128 * 128 + 1, 128, true ) == jkx::beastRange_t::Miss );
static_assert( jkx::BeastRangeJK3( 128 * 128 - 1, 256, true ) == jkx::beastRange_t::Hit );
static_assert( jkx::BeastRangeJK3( 128 * 128, 256, true ) == jkx::beastRange_t::Shock );

static_assert( !jkx::RancorVictimJK3( false, true, false, jkx::boltHolder_t::Wampa ) );
static_assert( jkx::RancorVictimJK3( false, false, false, jkx::boltHolder_t::Wampa ) );
static_assert( !jkx::RancorVictimJK3( false, false, false, jkx::boltHolder_t::Rancor ) );
static_assert( !jkx::RancorVictimJK3( false, false, true, jkx::boltHolder_t::None ) );
static_assert( jkx::RancorVictimJK3( true, true, true, jkx::boltHolder_t::None ) );
static_assert( !jkx::RancorVictimJK3( true, false, false, jkx::boltHolder_t::Wampa ) );
static_assert( !jkx::RancorVictimJK3( true, true, false, jkx::boltHolder_t::Other ) );
