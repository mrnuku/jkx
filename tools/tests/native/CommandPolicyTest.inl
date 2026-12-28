// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/CommandPolicy.h"

static_assert( !jkx::CommandExpiredMP( 4375, 16, 70 ) );
static_assert( jkx::CommandExpiredMP( 4376, 16, 70 ) );
static_assert( !jkx::CommandExpiredMP( 0, 16, 70 ) );
static_assert( !jkx::CommandExpiredMP( 4376, 16, 0 ) );
static_assert( jkx::CommandExpiredMP( 200000000, 16, 70 ) );
