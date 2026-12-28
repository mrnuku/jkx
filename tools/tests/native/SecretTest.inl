// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/entity/SecretPolicy.h"

static_assert( jkx::SecretTotal( 0, 0 ) == 0 );
static_assert( jkx::SecretTotal( 0, 5 ) == 5 );
static_assert( jkx::SecretTotal( 5, 5 ) == 5 );
static_assert( jkx::SecretTotal( 5, 0 ) == 5 );
static_assert( jkx::SecretTotal( 5, 2 ) == 2 );
