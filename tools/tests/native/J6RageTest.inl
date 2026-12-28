// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3/ai/JediRage.h"
#include "../../../src/game/jkx/jk3sp/ai/JediKnockdown.h"

static_assert( !jkx::JediRageCandidate( 5, 1, 100, 0 ) );
static_assert( !jkx::JediRageCandidate( 10, 75, 100, 0 ) );
static_assert( !jkx::JediRageCandidate( 10, 74, 100, 5 ) );
static_assert( jkx::JediRageCandidate( 10, 74, 100, 4 ) );
static_assert( jkx::JediRageCandidate( 6, 75, 101, 0 ) );
static_assert( 3 + jkx::JediRageDelta( 3, 0 ) == 8 );
static_assert( 9 + jkx::JediRageDelta( 9, 4 ) == 12 );
static_assert( jkx::JediRageStopDelta( 0 ) == -5 && jkx::JediRageStopDelta( 5 ) == 0 );
static_assert( jkx::JediKnockdownForwardJK3( 0.4f ) == 1 );
static_assert( jkx::JediKnockdownForwardJK3( -0.4f ) == -1 );
static_assert( jkx::JediKnockdownForwardJK3( 0.399f ) == 0 );
static_assert( jkx::JediKnockdownForwardJK3( -0.399f ) == 0 );
