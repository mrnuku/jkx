// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/DuelReview.h"
static_assert( !jkx::DuelRotationDue( 0, 10000 ) );
static_assert( !jkx::DuelRotationDue( 3000, 3000 ) );
static_assert( jkx::DuelRotationDue( 3000, 3001 ) );
static_assert( jkx::FillLiveDuelMP( false, true, true ) );
static_assert( !jkx::FillLiveDuelMP( false, false, false ) );
static_assert( !jkx::FillLiveDuelMP( true, true, true ) );
static_assert( jkx::FillLiveDuelMP( true, false, false ) );
