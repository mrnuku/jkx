// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3/ai/BeastTiming.h"

static_assert( jkx::BeastChargeRangeJK3( true, 270, 1 ) && jkx::BeastChargeRangeJK3( true, 430, 1 ) );
static_assert( !jkx::BeastChargeRangeJK3( true, 431, 1 ) && !jkx::BeastChargeRangeJK3( false, 339, 2 ) );
static_assert( jkx::BeastChargeRangeJK3( false, 340, 2 ) && jkx::BeastChargeRangeJK3( false, 660, 2 ) );
static_assert( jkx::BeastHeightBandJK3( 127, 2 ) == 0 && jkx::BeastHeightBandJK3( 128, 2 ) == 1 );
static_assert( jkx::BeastHeightBandJK3( 256, 2 ) == 2 );
static_assert( jkx::RancorSwingJK3( true, 750 ) == -1 && jkx::RancorSwingJK3( true, 1300 ) == -1 );
static_assert( jkx::RancorSwingJK3( true, 1301 ) == 0 && jkx::RancorSwingJK3( true, 1700 ) == 1 );
static_assert( jkx::RancorSwingJK3( false, 1100 ) == 1 && jkx::RancorSwingJK3( false, 1551 ) == 0 );
static_assert( !jkx::BeastCanFlinchJK3( 100, false ) && jkx::BeastCanFlinchJK3( 100, true ) );
