// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3/ai/Capture.h"

static_assert( !jkx::MonsterJointValidJK3( -1, false ) );
static_assert( jkx::MonsterJointValidJK3( 511, true ) && !jkx::MonsterJointValidJK3( 512, true ) );
static_assert( jkx::MonsterJointValidJK3( 512, false ) );
static_assert( jkx::MonsterReleaseClearJK3( 1, false ) );
static_assert( !jkx::MonsterReleaseClearJK3( 1, true ) && !jkx::MonsterReleaseClearJK3( 0.99f, false ) );
static_assert( jkx::WampaReleasePoseJK3( false, true, 0 ) );
static_assert( !jkx::WampaReleasePoseJK3( false, false, -1 ) );
static_assert( !jkx::WampaReleasePoseJK3( true, true, 0 ) );
static_assert( jkx::WampaReleasePoseJK3( false, false, 1 ) );
