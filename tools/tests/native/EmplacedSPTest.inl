// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/vehicle/EmplacedPolicy.h"

static_assert( !jkx::EmplacedUseReady( 1700, 1200 ) && jkx::EmplacedUseReady( 1701, 1200 ) );
static_assert( jkx::EmplacedFacing( false, true, true, 0, -1.0f ) );
static_assert( !jkx::EmplacedFacing( false, true, false, 2, -0.01f ) );
static_assert( jkx::EmplacedFacing( false, true, false, 2, 0.0f ) );
static_assert( !jkx::EmplacedFacing( true, true, true, 0, 1.0f ) );
static_assert( !jkx::EmplacedFacing( true, true, false, 0, 0.749f ) );
static_assert( jkx::EmplacedFacing( true, true, false, 0, 0.75f ) );
static_assert( jkx::EmplacedFacing( true, false, false, 0, -1.0f ) );
static_assert( !jkx::EmplacedVulnerable( false, 0 ) && jkx::EmplacedVulnerable( false, 4 ) );
static_assert( jkx::EmplacedVulnerable( true, 0 ) && !jkx::EmplacedVulnerable( true, 4 ) );
static_assert( !jkx::EmplacedUseScript( false, true, 0 ) );
static_assert( !jkx::EmplacedUseScript( true, false, 8 ) && jkx::EmplacedUseScript( true, true, 8 ) );
static_assert( jkx::EmplacedAmmo( 0, 999 ) == 999 && jkx::EmplacedAmmo( 995, 10 ) == 999 );
static_assert( jkx::EmplacedAmmo( 8, 42 ) == 50 && jkx::EmplacedAmmo( 0, 0 ) == 0 );
static_assert( jkx::EmplacedBlastDelay( false ) == 3000 && jkx::EmplacedBlastDelay( true ) == 0 );
static_assert( jkx::EmplacedBarrel( false, 1 ) == 1 && jkx::EmplacedBarrel( true, 1 ) == 0 );
static_assert( jkx::EmplacedAmmo( 0, 999, 0 ) == 0 );
static_assert( jkx::EmplacedAmmo( 240, 15, 250 ) == 250 );
static_assert( jkx::EmplacedAmmo( 200, -25, 250 ) == 175 );
