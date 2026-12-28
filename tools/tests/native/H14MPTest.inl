// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/hud/CenterPrint.h"
#include "src/game/jkx/common/hud/HudColor.h"
#include "src/game/jkx/gamesys/ViewOverlay.h"

static_assert( jkx::ServerTokenStopMP( '.' ) && jkx::ServerTokenStopMP( ':' ) && jkx::ServerTokenStopMP( '\n' ) );
static_assert( !jkx::ServerTokenStopMP( '_' ) && !jkx::ServerTokenStopMP( ',' ) );
static_assert( jkx::CenterTopMP( 144, 1 ) == 136 && jkx::CenterTopMP( 144, 3 ) == 120 );
static_assert( jkx::CenterLineBytesMP( "short\nsecond" ) == 5 );
static_assert( jkx::CenterLineBytesMP( "01234567890123456789012345678901234567890123456789more" ) == 50 );
static_assert( jkx::CenterLineBytesMP( "0123456789012345678901234567890123456789012345678\xc3\xa9" ) == 49 );
static_assert( jkx::FadeColor( 3000, 2800 ) == 1 && jkx::FadeColor( 3000, 2900 ) == 0.5f &&
			   jkx::FadeColor( 3000, 3000 ) == 0 );
static_assert( jkx::HudColorMP( '9' ) == 1 && jkx::HudColorMP( '8' ) == 0 && jkx::HudColorMP( 'a' ) == -1 );
static_assert( jkx::HudBorderMP( 1920, 640 ) == 3 && jkx::HudBorderMP( 1080, 480 ) == 2.25f );
