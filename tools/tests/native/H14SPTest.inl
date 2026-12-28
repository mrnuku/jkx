// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/camera/Interface.h"

static_assert( jkx::CenterDurationSP( false, 1.5f ) == 1500 );
static_assert( jkx::CenterDurationSP( true, 1.5f ) == 3000 );
static_assert( !jkx::ShowCenterTextSP( 0, jkx::CenterDurationSP( false, 0.f ), false ) );
static_assert( jkx::ShowCenterTextSP( 2999, jkx::CenterDurationSP( true, 0.f ), false ) );
static_assert( jkx::ScrollBreakSP( '!' ) && jkx::ScrollBreakSP( ' ' ) && !jkx::ScrollBreakSP( 'A' ) );
static_assert( jkx::ScrollBreakSP( 0x3002 ) && jkx::ScrollBreakSP( 0xff0c ) && !jkx::ScrollBreakSP( 0x672c ) );
static_assert( jkx::ScrollTextY( 51 ) == 478.f );
static_assert( jkx::ScrollTextY( 24051 ) == -1.f );
