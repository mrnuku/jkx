// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3sp/ai/Alora.h"

static_assert( jkx::AloraApproachJK3( true, true, 1, -31, false, false, 6401 ) );
static_assert( !jkx::AloraApproachJK3( true, true, 1, 0, false, false, 6400 ) );
static_assert( !jkx::AloraApproachJK3( true, true, 1, 32, false, false, 6401 ) );
static_assert( !jkx::AloraApproachJK3( false, true, 1, 0, false, false, 6401 ) );
static_assert( !jkx::AloraApproachJK3( true, true, 1, 0, false, true, 6401 ) );
static_assert( !jkx::AloraApproachJK3( true, true, 1, 0, true, false, 6401 ) );
static_assert( jkx::AloraSpinThrowJK3( 6, false, 14400 ) );
static_assert( !jkx::AloraSpinThrowJK3( 6, false, 14399 ) );
static_assert( !jkx::AloraSpinThrowJK3( 6, true, 14400 ) );
static_assert( !jkx::AloraSpinThrowJK3( 7, false, 14400 ) );
