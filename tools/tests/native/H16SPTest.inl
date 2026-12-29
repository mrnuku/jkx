// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/ItemFeedback.h"
#include "src/game/jkx/sp/WeaponSelection.h"
#include "src/game/jkx/hud/Selector.h"

static_assert( jkx::WeaponStripTimeSP( 0, 150, 0, 0 ) == 150 );
static_assert( jkx::WeaponStripTimeSP( 101, 150, 101, 0 ) == 0 );
static_assert( jkx::WeaponStripTimeSP( 101, 150, 0, 102 ) == 0 );
static_assert( jkx::WeaponStripTimeSP( 101, 150, 100, 0 ) == 150 );

static_assert( !jkx::LockedSpeechReadySP( 3000, 3000, 0, false ) );
static_assert( jkx::LockedSpeechReadySP( 3001, 3000, 3001, false ) );
static_assert( !jkx::LockedSpeechReadySP( 3001, 3000, 3002, false ) );
static_assert( !jkx::LockedSpeechReadySP( 3001, 3000, 0, true ) );
static_assert( jkx::PickupTextUntilSP( true, 3 ) == 5003 );
static_assert( jkx::PickupTextUntilSP( false, 3 ) == 0 );
