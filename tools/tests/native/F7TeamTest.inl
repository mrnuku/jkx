// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/TeamForce.h"

static_assert( jkx::TeamPowerDeadline( false, 100 ) == 0 && jkx::TeamPowerDeadline( true, 100 ) == 2100 );
static_assert( jkx::CanUseTeamPower( 1, 50, 0, 0, false ) && !jkx::CanUseTeamPower( 1, 49, 0, 0, false ) );
static_assert( !jkx::CanUseTeamPower( 2, 33, 2100, 2100, true ) && jkx::CanUseTeamPower( 2, 33, 2101, 2100, true ) );
static_assert( !jkx::TeamPowerRecipient( true, 0, 150, 30 ) && jkx::TeamPowerRecipient( false, 0, 150, 30 ) );
static_assert( jkx::TeamPowerRecipient( true, 149, 150, 100 ) && !jkx::TeamPowerRecipient( true, 150, 150, 0 ) );
static_assert( !jkx::TeamPowerRecipient( false, 1, 100, 100 ) && jkx::TeamPowerRecipient( false, 1, 100, 99 ) );
static_assert( jkx::TeamPowerAmount( 32 ) == 25 && jkx::TeamPowerRadius( 0 ) == 0 );
static_assert( jkx::TeamPowerAlphaMP( 1000 ) == 125 && jkx::TeamPowerAlphaMP( 7 ) == 0 );
static_assert( jkx::TeamPowerAlphaMP( 8 ) == 1 && jkx::TeamPowerAlphaMP( -1 ) == 0 );
static_assert( jkx::TeamPowerSelectedMP( 0x80000001u, 31 ) && jkx::TeamPowerSelectedMP( 0x80000001u, 0 ) );
static_assert( !jkx::TeamPowerSelectedMP( 0x80000001u, 1 ) && !jkx::TeamPowerSelectedMP( ~0u, 32 ) );
