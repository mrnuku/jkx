// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/Character.h"
#include "src/game/jkx/jk3mp/hud/SiegeMenu.h"
#include "src/game/jkx/mp/SaberLoadout.h"

static_assert( jkx::TeamAppearanceMP( true, false, false, true ) );
static_assert( jkx::TeamAppearanceMP( true, true, false, false ) );
static_assert( !jkx::TeamAppearanceMP( false, false, false, false ) );
static_assert( !jkx::TeamAppearanceMP( true, true, true, false ) );
static_assert( !jkx::TeamAppearanceMP( true, true, false, true ) );
static_assert( jkx::SaberColorMP( 3, jkx::TeamAppearanceMP( true, true, false, true ), 0, false ) == 3 );
static_assert( jkx::CurrentSiegeChoiceJK3MP( false, 1, 2, 1, 2 ) );
static_assert( !jkx::CurrentSiegeChoiceJK3MP( true, 1, 2, 1, 2 ) );
static_assert( !jkx::CurrentSiegeChoiceJK3MP( false, 1, 2, 2, 2 ) );
static_assert( !jkx::CurrentSiegeChoiceJK3MP( false, 1, 2, 1, 3 ) );
