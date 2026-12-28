// Copyright (C) 2026 JKX
#include "src/game/jkx/hud/Layers.h"

static_assert( jkx::Hide2D( true, 0 ) );
static_assert( !jkx::Hide2D( false, 0 ) );
static_assert( !jkx::Hide2D( true, 1 ) );
static_assert( !jkx::ShowClassicPlayer( true, true, false, 100 ) );
static_assert( !jkx::ShowClassicPlayer( true, false, true, 100 ) );
static_assert( jkx::ShowClassicPlayer( false, true, false, 100 ) );
static_assert( !jkx::ShowClassicPlayer( false, false, false, 0 ) );
static_assert( jkx::ShowSiegeItem( true, false, 3, 2 ) );
static_assert( !jkx::ShowSiegeItem( false, false, 3, 2 ) );
static_assert( !jkx::ShowSiegeItem( true, true, 3, 2 ) );
static_assert( !jkx::ShowSiegeItem( true, false, 0, 2 ) );
static_assert( jkx::SiegeItemYaw( 1024 ) == 180.0f );
static_assert( jkx::SiegeItemYaw( 2048 ) == 0.0f );
