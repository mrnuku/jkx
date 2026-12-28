// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/vehicle/Hatch.h"

static_assert( jkx::WalkerHealthSP( 0, 200, 0 ) == 200 );
static_assert( jkx::WalkerHealthSP( 0, 200, 1 ) == 250 );
static_assert( jkx::WalkerHealthSP( 0, 200, 2 ) == 300 );
static_assert( jkx::WalkerHealthSP( 450, 200, 2 ) == 450 );
static_assert( !jkx::WalkerBoardSP( true, false ) );
static_assert( !jkx::WalkerBoardSP( false, true ) );
static_assert( jkx::WalkerBoardSP( true, true ) );
static_assert( jkx::WalkerDeathSP( false, false ).count == 1 && jkx::WalkerDeathSP( false, false ).height == -15 );
static_assert( jkx::WalkerDeathSP( true, false ).count == 2 && jkx::WalkerDeathSP( true, false ).height == 180 );
static_assert( jkx::WalkerDeathSP( false, true ).count == 2 && jkx::WalkerDeathSP( false, true ).right == 20 );
static_assert( jkx::WalkerDeathSP( false, false ).HeightFromFoot( ) == 9 );
static_assert( jkx::WalkerDeathSP( false, false ).LeftOffset( 0 ) == 0 );
static_assert( jkx::WalkerDeathSP( false, true ).HeightFromFoot( ) == 204 );
static_assert( jkx::WalkerDeathSP( true, false ).HeightFromFoot( ) == 204 );
static_assert( jkx::WalkerDeathSP( false, true ).LeftOffset( 0 ) == -20 );
static_assert( jkx::WalkerDeathSP( true, false ).LeftOffset( 1 ) == 20 );
static_assert( jkx::WalkerDeathSP( true, true ).count == 2 );
static_assert( !jkx::WalkerEjectSP( false, false ) );
static_assert( jkx::WalkerEjectSP( false, true ) );
static_assert( jkx::WalkerEjectSP( true, false ) );
