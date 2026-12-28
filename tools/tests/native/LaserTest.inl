// Copyright (C) 2026 JKX
#include "src/game/jkx/common/entity/LaserPolicy.h"
#include "src/renderer/BeamGeometry.h"

static_assert( beamGeometry::SIDES == 6 );
static_assert( beamGeometry::Edge( 5 ) == 10 && beamGeometry::Edge( 6 ) == 0 );
static_assert( beamGeometry::PerpendicularAxis( 0, 0, 1 ) == 0 );
static_assert( beamGeometry::PerpendicularAxis( 1, 0, 0 ) == 1 );
static_assert( beamGeometry::PerpendicularAxis( 0.6f, 0.8f, 0 ) == 2 );

static_assert( jkx::LASER_RANGE == 2048.0f );
static_assert( jkx::LaserDamage( 0 ) == 1 );
static_assert( jkx::LaserDamage( 5 ) == 5 );
static_assert( jkx::LaserDamage( -1 ) == -1 );
static_assert( !jkx::LaserHit( 0.1f, 0, 1022 ) );
static_assert( jkx::LaserHit( 0.0f, 1, 1022 ) );
static_assert( jkx::LaserHit( 0.5f, 1021, 1022 ) );
static_assert( !jkx::LaserHit( 0.5f, 1022, 1022 ) );
static_assert( !jkx::LaserHit( 1.0f, 1, 1022 ) );
