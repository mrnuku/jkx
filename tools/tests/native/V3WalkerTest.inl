// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/vehicle/WalkerOrder.h"

static_assert( jkx::WalkerSightRangeSP( false, 500 ) == 1024 );
static_assert( jkx::WalkerSightRangeSP( true, 560 ) == 560 );
static_assert( jkx::WalkerSightRangeSP( false, 1200 ) == 1200 );
static_assert( !jkx::WalkerSideBankSP( 409600.75f ) );
static_assert( jkx::WalkerSideBankSP( 409601.0f ) );
static_assert( !jkx::WalkerSuspicionSP( 4499, 5000 ) );
static_assert( jkx::WalkerSuspicionSP( 4500, 5000 ) );
static_assert( jkx::WalkerSuspicionSP( 5000, 5000 ) );
static_assert( !jkx::WalkerSuspicionSP( 5001, 5000 ) );
