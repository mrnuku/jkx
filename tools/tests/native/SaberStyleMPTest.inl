// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/SaberStyle.h"
#include "src/game/jkx/mp/SaberStyle.h"

namespace {
constexpr bool QueuedStylesMP( ) {
	jkx::saberStyle_t style{ 1, 0 };
	style.Cycle( 3, true );
	style.Cycle( 3, true );
	if ( style.saberAnimLevel != 1 || style.DrawLevel( ) != 3 ) {
		return false;
	}
	style.UpdateAfterDeath( true, false );
	style.UpdateAfterDeath( false, true );
	if ( style.saberAnimLevel != 1 || style.saberCycleQueue != 3 ) {
		return false;
	}
	style.UpdateAfterDeath( false, false );
	if ( style.saberAnimLevel != 3 || style.saberCycleQueue ) {
		return false;
	}
	style.Cycle( 2, false );
	return style.saberAnimLevel == 1 && !style.saberCycleQueue;
}

static_assert( QueuedStylesMP( ) );
constexpr jkx::saberStylesJK3MP_t singleMP{ };
constexpr jkx::saberStylesJK3MP_t restrictedMP{ 0, 0, 6, 0, 0, 0, 0 };
constexpr jkx::saberStylesJK3MP_t dualMP{ 6, 32, 2, 32, 4, 0, 0 };
constexpr jkx::saberStylesJK3MP_t exclusiveMP{ 6, 32, 0, 0, 0, 0, 0 };
constexpr jkx::saberStylesJK3MP_t staffMP{ 7, 128, 126, 0, 0, 2, 0 };
constexpr jkx::saberStylesJK3MP_t customStaffMP{ 7, 128, 126, 0, 0, 3, 0 };
constexpr jkx::saberStylesJK3MP_t siegePairMP{ 6, 0, 0, 0, 0, 0, 64 };
constexpr jkx::saberStylesJK3MP_t siegeStaffMP{ 7, 128, 126, 0, 0, 2, 128 };
constexpr jkx::saberStylesJK3MP_t siegeSingleMP{ 0, 0, 4, 0, 0, 0, 12 };
static_assert( singleMP.Initial( 7, 3, false ) == 3 );
static_assert( singleMP.Initial( 6, 1, false ) == 1 );
static_assert( singleMP.Initial( 3, 1, true ) == 3 );
static_assert( restrictedMP.FirstValid( 2, true, false ) == 3 );
static_assert( restrictedMP.FirstValid( 2, false, false ) == 2 );
static_assert( dualMP.FirstValid( 2, true, false ) == 1 );
static_assert( dualMP.FirstValid( 2, true, true ) == 2 );
static_assert( dualMP.Correct( 5, true, false ) == 5 );
static_assert( exclusiveMP.Correct( 5, true, false ) == 6 );
static_assert( dualMP.Correct( 6, true, true ) == 1 );
static_assert( staffMP.Correct( 2, true, false ) == 7 );
static_assert( staffMP.Correct( 7, true, true ) == 2 );
static_assert( customStaffMP.Correct( 7, true, true ) == 3 );
static_assert( siegePairMP.Correct( 1, true, true ) == 1 );
static_assert( siegeStaffMP.Correct( 2, true, true ) == 2 );
static_assert( siegeSingleMP.Initial( 1, 1, true ) == 2 );
}
