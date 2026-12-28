// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/HowlerPolicy.h"

static_assert( jkx::HowlerNoticesPlayer( 65535 ) && !jkx::HowlerNoticesPlayer( 65536 ) );
static_assert( jkx::HowlerReachSP( false, false ) == 54 && jkx::HowlerReachSP( true, false ) == 128 );
static_assert( jkx::HowlerReachSP( true, true ) == 54 );
static_assert( !jkx::HowlerInterrupt( false, false, 9 ) && jkx::HowlerInterrupt( false, false, 10 ) );
static_assert( jkx::HowlerInterrupt( true, false, 1 ) && !jkx::HowlerInterrupt( true, true, 100 ) );
static_assert( jkx::HowlerRecovery( 0 ) == 1700 && jkx::HowlerRecovery( 0.999f ) == 1899 );
static_assert( jkx::HowlerRetreatAggressionJK3( 90000, false ) == 0 );
static_assert( jkx::HowlerRetreatAggressionJK3( 89999, false ) == 3 );
static_assert( jkx::HowlerRetreatAggressionJK3( 89999, true ) == 1 );
static_assert( jkx::HowlerContactJK3( 1, 800, 651 ) && !jkx::HowlerContactJK3( 1, 799, 651 ) );
static_assert( jkx::HowlerContactJK3( 2, 550, 351 ) && !jkx::HowlerContactJK3( 2, 550, 350 ) );
static_assert( jkx::HowlerContactJK3( 3, 950, 1801 ) && !jkx::HowlerContactJK3( 3, 950, 1800 ) );
