// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/BodyQueue.h"

static_assert( jkx::BodyPoseStartMP( 2000, 1, 21, 1000 ) == 1950 );
static_assert( jkx::BodyPoseStartMP( 2000, 5, 21, 1000 ) == 1750 );
static_assert( jkx::BodyPoseStartMP( 2000, 20, 21, 1000 ) == 1000 );
static_assert( jkx::BodyPoseStartMP( 2000, 21, 21, 1000 ) == 1000 );
static_assert( jkx::BodyPoseStartMP( 2000, 0, 21, 1000 ) == 1000 );
static_assert( jkx::BodyPoseStartMP( 2000, 1, 1, 0 ) == 2000 );
static_assert( jkx::BodyPoseStartMP( 2000, 1, 4, 100 ) == 1966 );
