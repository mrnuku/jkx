// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/force/Persistence.h"

static_assert( jkx::RestoreForceHoldSP( true, false, false, 1, true ) );
static_assert( jkx::RestoreForceHoldSP( true, false, true, 2, true ) );
static_assert( jkx::RestoreForceHoldSP( false, true, true, 3, true ) );
static_assert( !jkx::RestoreForceHoldSP( false, true, false, 3, true ) );
static_assert( !jkx::RestoreForceHoldSP( false, false, true, 3, true ) );
static_assert( !jkx::RestoreForceHoldSP( true, false, false, 0, true ) );
static_assert( !jkx::RestoreForceHoldSP( true, false, true, 2, false ) );
static_assert( jkx::RestoreForceLinkSP( true, 0x20001, 0x20001 ) );
static_assert( !jkx::RestoreForceLinkSP( true, 0x10001, 0x20001 ) );
static_assert( !jkx::RestoreForceLinkSP( false, 0x20001, 0x20001 ) );
static_assert( jkx::CampaignReserveSP( false, 275 ) == 100 );
static_assert( jkx::CampaignReserveSP( true, 0 ) == 100 );
static_assert( jkx::CampaignReserveSP( true, 275 ) == 275 );
static_assert( jkx::CampaignEntryPowerSP( 100, false, true, 0 ) == 0 );
static_assert( jkx::CampaignEntryPowerSP( 100, false, true, 175 ) == 175 );
static_assert( jkx::CampaignEntryPowerSP( 275, true, true, 83 ) == 275 );
static_assert( jkx::CampaignEntryPowerSP( 150, false, false, 0 ) == 150 );
static_assert( jkx::ForceRegenBalanceJK3( 270, 275, 10 ) == 275 );
static_assert( jkx::ForceRegenBalanceJK3( 170, 100, 2 ) == 170 );
static_assert( jkx::ForceRegenIntervalJK3( 85, true ) == 170 );
