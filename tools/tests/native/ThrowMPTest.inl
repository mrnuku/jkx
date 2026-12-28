// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/Throw.h"

static_assert( jkx::PushMissileMP( false, true, false ) );
static_assert( !jkx::PushMissileMP( true, true, false ) );
static_assert( !jkx::PushMissileMP( false, false, false ) );
static_assert( !jkx::PushMissileMP( false, true, true ) );
static_assert( jkx::PushButtonJK3MP( false, 2 ) );
static_assert( !jkx::PushButtonJK3MP( true, 2 ) );
static_assert( !jkx::PushButtonJK3MP( false, 1 ) );
static_assert( jkx::ThrowReachMP( 1023, 0.6f, true, false, false ) );
static_assert( !jkx::ThrowReachMP( 1024, 1, true, true, true ) );
static_assert( !jkx::ThrowReachMP( 1, 0.599f, true, true, true ) );
static_assert( !jkx::ThrowReachMP( 1, 1, false, false, true ) );
static_assert( jkx::ThrowReachMP( 1, 1, false, true, true ) );
static_assert( jkx::ReflectedSpeedMP( 900, true ) == 1350 );
static_assert( jkx::ReflectedSpeedMP( 900, false ) == 900 );

// Initial state may arrive before the first snapshot of a reflected
// missile. Preserve its speed through later legs but never across reuse.
static_assert( jkx::missileSpeedMP_t{ 400, 2000, 1350 }.Matches( 400, 2000 ) );
static_assert( jkx::missileSpeedMP_t{ 400, 2000, 1350 }.Matches( 400, 2300 ) );
static_assert( !jkx::missileSpeedMP_t{ 400, 2000, 1350 }.Matches( 400, 1999 ) );
static_assert( !jkx::missileSpeedMP_t{ 400, 2000, 1350 }.Matches( 4496, 2300 ) );

static_assert( jkx::EjectRiderJK3MP( true, 1, 200, true ) );
static_assert( jkx::EjectRiderJK3MP( false, 3, 128, false ) );
static_assert( !jkx::EjectRiderJK3MP( false, 3, 128.1f, false ) );
static_assert( !jkx::EjectRiderJK3MP( false, 2, 1, false ) );
static_assert( !jkx::EjectRiderJK3MP( false, 3, 64, true ) );
