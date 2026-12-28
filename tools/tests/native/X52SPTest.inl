// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/HowlerPolicy.h"
#include "../../../src/game/jkx/jk3sp/ai/SandPolicy.h"

static_assert( jkx::HowlerBite( true, false, 2916, false, true ) );
static_assert( !jkx::HowlerBite( true, false, 2917, false, true ) );
static_assert( jkx::HowlerBite( true, false, 2917, false, false ) );
static_assert( !jkx::HowlerBite( true, false, 2900, true, true ) );
static_assert( !jkx::HowlerBite( false, false, 2900, false, false ) );
static_assert( !jkx::HowlerBite( true, true, 2900, false, false ) );
static_assert( jkx::HOWLER_BITE_DELAY == 200 && jkx::HOWLER_PAIN_HOLD == 2900 );
static_assert( jkx::HowlerRetainJK3SP( 11000, 1000, 10000 ) );
static_assert( !jkx::HowlerRetainJK3SP( 16001, 1000, 15000 ) );
static_assert( jkx::SandTracks( false, true, 2500, 40000 ) );
static_assert( !jkx::SandTracks( false, true, 2499, 40000 ) );
static_assert( !jkx::SandTracks( false, false, 2500, 1 ) );
static_assert( jkx::SandTracks( true, false, 1, 99999 ) );
static_assert( !jkx::SandTracks( true, true, 0, 1 ) );
static_assert( !jkx::SandLeaveTurf( 0, 100, 500 ) );
static_assert( !jkx::SandLeaveTurf( 10, 99, 100 ) );
static_assert( jkx::SandLeaveTurf( 10, 99, 101 ) );
static_assert( !jkx::SandLeaveTurf( 10, 121, 120 ) );
static_assert( !jkx::SandSpray( 3700 ) && jkx::SandSpray( 3701 ) );
static_assert( !jkx::SandSpray( 1600 ) && jkx::SandSpray( 1601 ) && !jkx::SandSpray( 1900 ) );
