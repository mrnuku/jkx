// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/weapon/SaberVisual.h"

static_assert( jkx::SaberTrailLife( false, false, 200, 0, false, false, false ) == 40 );
static_assert( jkx::SaberTrailLife( false, true, 0, 0, true, false, false ) == 40 );
static_assert( jkx::SaberTrailLife( true, false, 0, 0, false, false, true ) == 30 );
static_assert( jkx::SaberTrailLife( true, false, 200, 1, false, false, false ) == 100 );
static_assert( jkx::SaberTrailLife( true, true, 200, 1, false, false, false ) == 80 );
static_assert( jkx::SaberTrailLife( true, true, 0, 0, false, true, false ) == 150 );
static_assert( jkx::SaberTrailLife( true, true, 2000, 0, false, false, false ) == 400 );
static_assert( jkx::SaberTrailLife( true, true, 0, 2, true, true, true ) == 0 );
static_assert( jkx::SaberTrailLife( true, false, 0, 0, false, false, false ) == 0 );
static_assert( !jkx::SaberTrailStale( false, 80 ) && jkx::SaberTrailStale( false, 81 ) );
static_assert( !jkx::SaberTrailStale( true, 1999 ) && jkx::SaberTrailStale( true, 2000 ) );
static_assert( jkx::SaberTrailStale( false, -1 ) );
static_assert( !jkx::SaberTrailSampleDue( false, 2, 2 ) && jkx::SaberTrailSampleDue( false, 3, 1 ) );
static_assert( !jkx::SaberTrailSampleDue( true, 0, 2 ) && jkx::SaberTrailSampleDue( true, 1, 2 ) );
static_assert( !jkx::SaberTrailSampleDue( true, 1, 1 ) );
static_assert( jkx::SaberClashSize( false, 0, 2000 ) == jkx::SaberClashSize( false, 0, 800 ) );
static_assert( jkx::SaberClashSize( true, 99, 1200 ) > 0 );
static_assert( jkx::SaberClashSize( true, 0, 1201 ) == 0 );
static_assert( jkx::SaberClashSize( false, 100, 0 ) == 0 );
