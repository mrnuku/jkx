// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/ai/Twins.h"
#include "../../../src/game/jkx/jk3sp/ai/JediRecovery.h"

// Only a previously frozen kneel needs its exact frame reconstructed
// on load. A moving descent or a replacement pose owns its own clock.
static_assert( jkx::RoshSetKneelFrameJK3( true, true, -1 ) );
static_assert( !jkx::RoshSetKneelFrameJK3( true, true, 2500 ) );
static_assert( !jkx::RoshSetKneelFrameJK3( true, false, -1 ) );
static_assert( !jkx::RoshSetKneelFrameJK3( false, true, -1 ) );
static_assert( jkx::RoshSetKneelFrameJK3( false, true, 2500 ) );
static_assert( jkx::RoshSetKneelFrameJK3( false, false, 2500 ) );

static_assert( !jkx::JediPoseReplacedJK3( true, true, 2500, 2500 ) );
static_assert( jkx::JediPoseReplacedJK3( false, false, 2499, 2500 ) );
static_assert( !jkx::JediPoseReplacedJK3( false, false, 2500, 2500 ) );
static_assert( jkx::JediPoseReplacedJK3( false, true, 2600, 2500 ) );
