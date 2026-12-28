// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/vehicle/EmplacedPolicy.h"

static_assert( int( 150 * jkx::EmplacedDamageScale( true ) ) == 15 );
static_assert( int( 150 * jkx::EmplacedDamageScale( false ) ) == 150 );
static_assert( jkx::MountedTailScale( -1, 30 ) == 0.05f );
static_assert( jkx::MountedTailScale( 0, 75 ) == 0.05f );
static_assert( jkx::MountedTailScale( 15, 30 ) == 0.525f );
static_assert( jkx::MountedTailScale( 30, 30 ) == 1.0f );
static_assert( jkx::MountedTailScale( 30, 75 ) > 0.42f && jkx::MountedTailScale( 30, 75 ) < 0.44f );
static_assert( jkx::MountedTailScale( 74, 75 ) < 1.0f && jkx::MountedTailScale( 75, 75 ) == 1.0f );
