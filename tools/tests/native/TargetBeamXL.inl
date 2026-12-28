// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/entity/TargetBeam.h"

static_assert( jkx::TargetBeamIdentifier( "env/targ_beam" ) );
static_assert( jkx::TargetBeamIdentifier( "reactor/blue-2" ) );
static_assert( !jkx::TargetBeamIdentifier( "" ) );
static_assert( !jkx::TargetBeamIdentifier( "../env/targ_beam" ) );
static_assert( !jkx::TargetBeamIdentifier( "env//targ_beam" ) );
static_assert( !jkx::TargetBeamIdentifier( "/env/targ_beam" ) );
static_assert( !jkx::TargetBeamIdentifier( "env/" ) );
static_assert( !jkx::TargetBeamLegacyLine( true, true ) && jkx::TargetBeamImpact( 0 ) );
static_assert( !jkx::TargetBeamImpact( 16 ) );
