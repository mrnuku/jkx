// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/entity/TargetBeam.h"
#include "src/game/jkx/jk3sp/ai/Twins.h"

static_assert( jkx::KothosHandJK3( false, false )[ 0 ] == 'r' );
static_assert( jkx::KothosHandJK3( false, true )[ 0 ] == 'l' );
static_assert( jkx::KothosHandJK3( true, false )[ 0 ] == 'l' );
static_assert( jkx::KothosHandJK3( true, true )[ 0 ] == 'r' );
static_assert( jkx::TargetBeamImpact( 2 | 4 | 8 ) );
static_assert( !jkx::TargetBeamImpact( 16 ) && !jkx::TargetBeamImpact( 16 | 2 ) && jkx::TargetBeamOpen( 16 | 2 ) );
