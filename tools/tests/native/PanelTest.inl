// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/camera/PanelPolicy.h"

static_assert( !jkx::PanelExit( false, 200, 200, true, true, true ) );
static_assert( jkx::PanelExit( false, 201, 200, false, true, false ) );
static_assert( !jkx::PanelExit( true, 201, 200, false, true, false ) );
static_assert( jkx::PanelExit( true, 201, 200, false, false, true ) );
static_assert( jkx::PanelExit( true, 201, 200, true, false, false ) );
static_assert( jkx::PanelShot( 201, 200, false, true ) );
static_assert( !jkx::PanelShot( 200, 200, true, true ) );
static_assert( !jkx::PanelShot( 201, 200, false, false ) );
static_assert( jkx::PanelLimit( 150, 0 ) == 150 );
static_assert( jkx::PanelLimit( 88, 85 ) == 85 );
static_assert( jkx::PanelLimit( -71, 70 ) == -70 );
static_assert( jkx::PanelShotRadius( true ) == 9 && jkx::PanelShotRadius( false ) == 7 );
static_assert( jkx::PanelFov( true ) == 90 && jkx::PanelFov( false ) == 50 );
