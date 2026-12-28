// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/JediSpecial.h"

static_assert( jkx::JediIncomingBladeJK3MP( 199, 0.501f ) );
static_assert( !jkx::JediIncomingBladeJK3MP( 200, 1 ) );
static_assert( !jkx::JediIncomingBladeJK3MP( 199, 0.5f ) );
static_assert( !jkx::JediIncomingBladeJK3MP( 1, -1 ) );
static_assert( jkx::JediAmbushDangerJK3MP( true, false ) );
static_assert( jkx::JediAmbushDangerJK3MP( false, true ) );
static_assert( !jkx::JediAmbushDangerJK3MP( false, false ) );
static_assert( jkx::JediFollowHiltJK3MP( 0 ) );
static_assert( !jkx::JediFollowHiltJK3MP( 0.001f ) );
