// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ActionCamera.h"

static_assert( !jkx::ActionSampleJK3MP( 0, -1 ) );
static_assert( !jkx::ActionSampleJK3MP( 400, 401 ) );
static_assert( jkx::ActionSampleJK3MP( 400, 100 ) );
static_assert( !jkx::ActionSampleJK3MP( 401, 100 ) );
static_assert( jkx::ActionBlendJK3MP( 4096.0f, 1.0f ) == 0.0f );
static_assert( jkx::ActionBlendJK3MP( 4097.0f, 1.0f ) == 0.1f );
static_assert( jkx::ActionBlendJK3MP( 4097.0f, 0.5f ) == 0.05f );
