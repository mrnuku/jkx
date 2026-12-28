// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/JediAmbush.h"
#include "../../../src/game/jkx/jk3sp/ai/JediTactics.h"
#include "../../../src/game/jkx/sp/ai/JediCone.h"

static_assert( !jkx::JediAmbushRange( 0, 0, true ) );
static_assert( jkx::JediAmbushRange( 512, 64 * 64, false ) );
static_assert( !jkx::JediAmbushRange( 513, 0, true ) );
static_assert( !jkx::JediAmbushRange( 1, 64 * 64 + 1, false ) );
static_assert( jkx::JediAmbushRange( 1, 384 * 384, true ) );
static_assert( !jkx::JediAmbushRange( 1, 384 * 384 + 1, true ) );
static_assert( jkx::JediConeTargetSP( 2, 2, 0.3f ) );
static_assert( !jkx::JediConeTargetSP( 1, 2, 1.0f ) );
static_assert( !jkx::JediConeTargetSP( 1, 1, 0.299f ) );

static_assert( jkx::JediCanTauntJK3SP( 100, 100, 100, false, false ) );
static_assert( !jkx::JediCanTauntJK3SP( 100, 101, 0, false, false ) );
static_assert( !jkx::JediCanTauntJK3SP( 100, 0, 101, false, false ) );
static_assert( !jkx::JediCanTauntJK3SP( 100, 0, 0, true, false ) );
static_assert( !jkx::JediCanTauntJK3SP( 100, 0, 0, false, true ) );
static_assert( jkx::JediExtinguishTauntJK3SP( 5 ) );
static_assert( !jkx::JediExtinguishTauntJK3SP( 6 ) );
static_assert( !jkx::JediExtinguishTauntJK3SP( 7 ) );
