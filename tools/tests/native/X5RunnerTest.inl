// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/entity/TargetPolicy.h"

static_assert( !*jkx::RestoredRunnerCallback( false, 0, "primary", "alternate" ) );
static_assert( *jkx::RestoredRunnerCallback( false, -1, "primary", "alternate" ) == 'p' );
static_assert( *jkx::RestoredRunnerCallback( false, 1, "primary", "alternate" ) == 'a' );
static_assert( *jkx::RestoredRunnerCallback( true, 0, "replacement", "alternate" ) == 'r' );
static_assert( *jkx::RestoredRunnerCallback( true, 1, "replacement", "alternate" ) == 'r' );
static_assert( !*jkx::RestoredRunnerCallback( true, 1, "", "alternate" ) );
