// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/force/Lifecycle.h"

static_assert( jkx::ForceAvailableSP( 20, 20 ) && !jkx::ForceAvailableSP( 19, 20 ) );
static_assert( jkx::ForceAvailableSP( 0, 10, true ) && !jkx::ForceAvailableSP( 0, 10 ) );
static_assert( !jkx::MountedForceSP( false, true, 1 ) && jkx::MountedForceSP( true, true, 1 ) );
static_assert( !jkx::MountedForceSP( true, false, 1 ) && !jkx::MountedForceSP( true, true, 2 ) );
static_assert( !jkx::RestrictForceHandsJK3( true, false, true, 1 ) );
static_assert( jkx::RestrictForceHandsJK3( true, false, true, 3 ) );
static_assert( jkx::RestrictForceHandsJK3( false, true, false, 1 ) );
static_assert( !jkx::ForceRegenDueSP( 50, 50, false, false, false, false ) );
static_assert( jkx::ForceRegenDueSP( 51, 50, false, false, false, true ) );
static_assert( !jkx::ForceRegenDueSP( 51, 50, false, false, true, true ) );
static_assert( !jkx::ForceRegenDueSP( 51, 50, true, false, false, false ) );
static_assert( !jkx::ForceRegenDueSP( 51, 50, false, true, true, false ) );
static_assert( jkx::ForceDeactivateDelayJK3( false, false, false, false, false ) == 1500 );
static_assert( jkx::ForceDeactivateDelayJK3( false, false, false, false, true ) == 500 );
static_assert( jkx::RoshTwinInRangeJK3( 512 * 512 ) && !jkx::RoshTwinInRangeJK3( 512 * 512 + 1 ) );
static_assert( jkx::LightningDeadlineSP( 1, 200, true, 375 ) == 375 );
static_assert( jkx::LightningDeadlineSP( 2, 200, true, 340 ) == 700 );
static_assert( jkx::LightningDeadlineSP( 3, 300, false, 700 ) == 700 );
static_assert( jkx::LightningCooldownSP( 1 ) == 3000 && jkx::LightningCooldownSP( 2 ) == 1000 );
static_assert( !jkx::LightningReadySP( 3, 1700, 1701, 100 ) && jkx::LightningReadySP( 3, 1701, 1701, 25 ) );
static_assert( !jkx::LightningReadySP( 1, 5000, 4000, 24 ) && !jkx::LightningReadySP( 0, 5000, 4000, 100 ) );
