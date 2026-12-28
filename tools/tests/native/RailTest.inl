// Copyright (C) 2026 JKX
#include "StormTest.inl"
#include "src/game/jkx/entity/OutsidePolicy.h"

static_assert( !jkx::WeatherOutside( false, false, false, false ) );
static_assert( jkx::WeatherOutside( false, true, true, false ) );
static_assert( !jkx::WeatherOutside( false, true, true, true ) );
static_assert( jkx::WeatherOutside( true, false, false, false ) );
static_assert( !jkx::WeatherOutside( true, false, true, false ) );
static_assert( !jkx::WeatherOutside( true, true, false, false ) );
static_assert( jkx::WeatherOutside( true, true, true, false ) );
static_assert( jkx::WeatherGrid( -16 ) == 0 && jkx::WeatherGrid( -17 ) == -32 );
static_assert( jkx::WeatherGrid( 48 ) == 32 && jkx::WeatherGrid( 49 ) == 64 );

#include "src/game/jkx/jk3sp/entity/RailPolicy.h"

static_assert( jkx::RailSnap( -16, 32 ) == 0 && jkx::RailSnap( -17, 32 ) == -32 );
static_assert( jkx::RailSnap( 48, 32 ) == 32 && jkx::RailSnap( 49, 32 ) == 64 );
static_assert( !jkx::RailAvailable( 199, 200, 125, false, false ) );
static_assert( !jkx::RailAvailable( 200, 200, 201, false, false ) );
static_assert( !jkx::RailAvailable( 200, 200, 200, true, true ) );
static_assert( jkx::RailAvailable( 200, 200, 200, false, true ) && jkx::RailAvailable( 200, 200, 200, true, false ) );
static_assert( ( jkx::RailMask( 1, 3 ) & jkx::RailMask( 3, 1 ) ) != 0 );
static_assert( ( jkx::RailMask( 1, 3 ) & jkx::RailMask( 4, 1 ) ) == 0 );
static_assert( jkx::RailMask( 0, 31 ) == 0x7fffffffu );
static_assert( jkx::RailEraseRow( 10, 95 ) == 0 && jkx::RailEraseRow( 0, 95 ) == 85 );
static_assert( !jkx::RailPassingSound( false, true, false, true, 11, 999, 0 ) );
static_assert( !jkx::RailPassingSound( true, false, false, true, 11, 999, 0 ) );
static_assert( !jkx::RailPassingSound( true, true, true, true, 11, 999, 0 ) );
static_assert( !jkx::RailPassingSound( true, true, false, true, 10, 2500, 1 ) );
static_assert( jkx::RailPassingSound( true, true, false, true, 11, 2999, -1 ) );
static_assert( !jkx::RailPassingSound( true, true, false, true, 11, 3000, 1 ) );
static_assert( !jkx::RailPassingSound( true, true, false, false, 1, 1499, -0.45f ) );
static_assert( jkx::RailPassingSound( true, true, false, false, 1, 1499, -0.44f ) );
static_assert( !jkx::RailPassingSound( true, true, false, false, 1, 1500, 0 ) );
