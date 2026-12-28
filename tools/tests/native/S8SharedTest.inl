// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/weapon/SaberFlightContact.h"

static_assert( jkx::BlockedDisarmSideSP( jkx::LS_K1_TR ) == 1 );
static_assert( jkx::BlockedDisarmSideSP( jkx::LS_K1_BL ) == -1 );
static_assert( jkx::BlockedDisarmSideSP( jkx::LS_K1_T_ ) == 0 );
static_assert( jkx::BlockedDisarmHeightSP( jkx::LS_K1_T_ ) == 2 );
static_assert( jkx::BlockedDisarmHeightSP( jkx::LS_K1_BR ) == -1 );
static_assert( jkx::BlockedDisarmHeightSP( jkx::LS_K1_TL ) == 1 );
static_assert( jkx::FlightGuardExtentMP( false, false ) == 24.0f );
static_assert( jkx::FlightGuardExtentMP( false, true ) == 8.0f );
static_assert( jkx::FlightGuardExtentMP( true, true ) == 3.0f );
static_assert( jkx::ExtraDefenseJK3MP( jkx::LS_DUAL_SPIN_PROTECT ) );
static_assert( jkx::ExtraDefenseJK3MP( jkx::LS_A3_SPECIAL ) );
static_assert( !jkx::ExtraDefenseJK3MP( jkx::LS_A_T2B ) );
static_assert( jkx::FlightSwatLimitSP( false, 3, 5 ) == 5 );
static_assert( jkx::FlightSwatLimitSP( true, 2, 0 ) == 2 );
static_assert( jkx::FlightSwatLimitSP( true, 3, 0 ) == 1 );
static_assert( jkx::FlightSwatLimitSP( true, 3, 1 ) == 0 );
static_assert( jkx::BreakableMoveJK3SP( jkx::LS_READY ) );
static_assert( !jkx::BreakableMoveJK3SP( jkx::LS_A_T2B ) );
static_assert( !jkx::BreakableMoveJK3SP( jkx::LS_S_TL2BR ) );
static_assert( !jkx::BreakableMoveJK3SP( jkx::LS_T1_BL__L ) );
static_assert( !jkx::BreakableMoveJK3SP( jkx::LS_JUMPATTACK_DUAL ) );
static_assert( jkx::HiltBreakRollJK3SP( true, 50 ) );
static_assert( jkx::HiltBreakRollJK3SP( false, 0 ) );
static_assert( !jkx::HiltBreakRollJK3SP( false, 1 ) );
