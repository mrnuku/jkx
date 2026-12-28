// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/entity/TargetBeam.h"

static_assert( jkx::TargetBeamAutomatic( 0 ) );
static_assert( !jkx::TargetBeamAutomatic( 1 ) );
static_assert( !jkx::TargetBeamAutomatic( 8 ) );
static_assert( jkx::TargetBeamAutomatic( 2 | 4 | 16 ) );
static_assert( jkx::TargetBeamNextThink( 500, true ) == 550 );
static_assert( jkx::TargetBeamNextThink( 500, false ) == 600 );
static_assert( jkx::TargetBeamDebounce( 500, 35, -20 ) == 580 );
static_assert( jkx::TargetBeamDebounce( 500, 100, 19 ) == 619 );
static_assert( jkx::TargetBeamDebounce( 500, 210.8f, -10 ) == 700 );
static_assert( !jkx::TargetBeamCanUse( true, false ) );
static_assert( !jkx::TargetBeamCanUse( false, true ) );
static_assert( jkx::TargetBeamCanUse( false, false ) );
static_assert( jkx::TargetBeamOpen( 2 | 8 ) );
static_assert( !jkx::TargetBeamOpen( 4 | 16 ) );
static_assert( jkx::TargetBeamLegacyLine( false, true ) );
static_assert( !jkx::TargetBeamLegacyLine( true, true ) );
static_assert( !jkx::TargetBeamLegacyLine( false, false ) );
