// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/JediPredictionPolicy.h"

static_assert( jkx::JediEnemyLead( 0.0f ) == 0.0f );
static_assert( jkx::JediEnemyLead( 10.0f ) == 3.0f );
static_assert( jkx::JediEnemyRange( 80.0f, true, 40.0f, 16.0f ) == 0.0f );
static_assert( jkx::JediEnemyRange( 80.0f, true, 48.0f, 16.0f ) == -8.0f );
static_assert( jkx::JediEnemyRange( 80.0f, false, 48.0f, 16.0f ) == 80.0f );
static_assert( jkx::JediStrikeRangeJK3SP( 0, 180, false, 0, 0 ) );
static_assert( jkx::JediStrikeRangeJK3SP( 32, -30, false, 0, 0 ) );
static_assert( jkx::JediStrikeRangeJK3SP( 32, 30, false, 0, 0 ) );
static_assert( !jkx::JediStrikeRangeJK3SP( 32, 31, true, 100, 100 ) );
static_assert( !jkx::JediStrikeRangeJK3SP( 33, 0, true, 100, 100 ) );
static_assert( !jkx::JediStrikeRangeJK3SP( 63, 0, false, 0, 100 ) );
static_assert( jkx::JediStrikeRangeJK3SP( 64, 180, false, 0, 64 ) );
static_assert( !jkx::JediStrikeRangeJK3SP( 64, 0, true, 63, 100 ) );
static_assert( jkx::JediStrikeRangeJK3SP( 64, 0, true, 64, 0 ) );
