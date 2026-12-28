// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/ai/JediRecovery.h"
#include "../../../src/game/jkx/sp/weapon/Trigger.h"

// A close Drain request during a staff kata cannot cancel the attack.
static_assert( !jkx::JediDrainCommandJK3( true, false, true ) );
static_assert( jkx::JediDrainCommandJK3( true, false, false ) );
static_assert( jkx::JediDrainCommandJK3( true, true, true ) );
static_assert( !jkx::JediDrainCommandJK3( false, true, true ) );

// Only a grab, on either end, suspends weapon commands.
static_assert( jkx::DrainBlocksTriggerSP( true, 100, 0, 101, true ) );
static_assert( jkx::DrainBlocksTriggerSP( true, 100, 101, 0, false ) );
static_assert( !jkx::DrainBlocksTriggerSP( true, 100, 0, 101, false ) );
static_assert( !jkx::DrainBlocksTriggerSP( true, 100, 100, 100, true ) );
