// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/weapon/SaberPressure.h"

namespace jkx {
static_assert( LockPressureSP( false, 5, 2, 1, 2, true, true, 3, 3, false ) == 7 );
static_assert( LockPressureSP( true, 5, 2, 0, 0, false, false, 3, 0, false ) == 4 );
static_assert( LockPressureSP( true, 3, 1, -1, 0, false, false, 3, 0, true ) == 1 );
static_assert( LockPressureSP( true, 3, 1, 1, 2, true, true, 1, 3, false ) == 7 );
static_assert( LockSuperBreakJK3SP( true, false, 4 ) && LockSuperBreakJK3SP( true, true, 0 ) );
static_assert( !LockSuperBreakJK3SP( true, true, 1 ) && !LockSuperBreakJK3SP( false, false, 0 ) );
static_assert( LockDisarmStrengthJK3SP( 2, 2, true, true, 0, true, false ) == 3 );
static_assert( LockDisarmStrengthJK3SP( 3, 0, false, false, 3, true, true ) == 7 );
static_assert( LockHandChanceJK3SP( false, false, true, false, 25 ) );
static_assert( !LockHandChanceJK3SP( false, false, false, true, 51 ) );
static_assert( !LockHandChanceJK3SP( true, false, false, false, 1 ) );
static_assert( !LockHandChanceJK3SP( false, true, true, false, 1 ) );
}

#include "../../../src/game/jkx/weapon/SaberSuperBreak.h"

namespace jkx {
static_assert( SaberSuperBreakPowerJK3( "BOTH_LK_DL_S_S_SB_1_W", 450, 900, 0 ) == 5 );
static_assert( SaberSuperBreakPowerJK3( "BOTH_LK_DL_S_S_SB_1_W", 450, 900, 8 ) == 0 );
static_assert( SaberSuperBreakPowerJK3( "BOTH_LK_S_S_T_SB_1_W", 399, 150, 0 ) == 0 );
static_assert( SaberSuperBreakPowerJK3( "BOTH_LK_S_S_T_SB_1_W", 400, 149, 0 ) == 0 );
static_assert( SaberSuperBreakPowerJK3( "BOTH_LK_S_S_T_SB_1_W", 400, 150, 0 ) == 5 );
static_assert( SaberSuperBreakPowerJK3( "BOTH_LK_ST_DL_T_SB_1_W", 500, 300, 0 ) == 0 );
static_assert( SaberSuperBreakPowerJK3( "BOTH_LK_ST_DL_T_SB_1_L", 500, 300, 0 ) == -1 );
static_assert( SaberSuperBreakPowerJK3( "BOTH_LK_ST_DL_T_B_1_W", 500, 300, 0 ) == -1 );
}
