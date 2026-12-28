// Copyright (C) 2026 JKX
#include "src/game/jkx/weapon/SaberEntry.h"

namespace jkx {
static_assert( LockHiltsJK3( false, false, true, true, false ) );
static_assert( !LockHiltsJK3( false, true, true, false, true ) );
static_assert( !LockHiltsJK3( true, false, true, true, false ) );
static_assert( LockHiltsJK3( true, false, true, false, false ) );
static_assert( !LockHiltsJK3( true, false, false, true, true ) );
static_assert( !LockTraceJK3MP( 1, false, 0, false, false, false ) );
static_assert( LockTraceJK3MP( 2, true, 1, false, false, false ) );
static_assert( !LockTraceJK3MP( 2, true, 2, false, false, false ) );
static_assert( !LockTraceJK3MP( 50, false, 0, false, false, true ) );
static_assert( !LockChanceJK3MP( true, 1, 2, 2, []( int ) {
	return 2;
} ) );
static_assert( LockChanceJK3MP( false, 1, 2, 2, []( int ) {
	return 2;
} ) );
static_assert( LockChanceJK3MP( true, 1, 3, 2, []( int ) {
	return 3;
} ) );
static_assert( !LockChanceJK3MP( true, 1, 3, 2, []( int ) {
	return 4;
} ) );
static_assert( LockChanceJK3MP( true, 1, 3, 2, []( int bound ) {
	return bound == 10 ? 4 : 1;
} ) );
static_assert( LockDirectionMP( LS_A_TR2BL, LS_PARRY_LR, false ) == LS_A_BL2TR );
static_assert( LockDirectionMP( LS_A_TR2BL, LS_PARRY_LR, true ) == LS_A_TR2BL );
static_assert( LockDirectionMP( LS_A_TL2BR, LS_A_BL2TR, false ) == LS_A_BR2TL );
static_assert( LockOrientationMP( LS_A_L2R, LOCK_CCW ) == LOCK_CW );
static_assert( LockOrientationMP( LS_A_R2L, LOCK_CW ) == LOCK_CCW );
static_assert( RandomLockCutMP( 0 ) == LS_A_T2B && RandomLockCutMP( 6 ) == LS_A_L2R );
static_assert( LockEntryFrame( false, true, false, 31, 0.85f ) == 15 );
static_assert( LockEntryFrame( true, true, false, 31, 0.85f ) == 26 );
static_assert( LockEntryFrame( true, false, false, 31, 0.85f ) == 26 );
static_assert( LockEntryFrame( true, false, true, 31, 0.85f ) == 27 );
static_assert( LockEntryFrame( false, false, true, 31, 0.85f ) == 26 );
} // namespace jkx
