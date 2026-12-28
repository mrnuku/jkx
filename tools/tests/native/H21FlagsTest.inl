// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/hud/Flags.h"

static_assert( jkx::FlagStatusMP( false, true, false, true ).x == 2 );
static_assert( jkx::FlagStatusMP( false, true, true, true ).x == 36 );
static_assert( jkx::FlagStatusMP( false, true, true, false ).x == 2 );
static_assert( jkx::FlagStatusMP( false, true, true, false ).y == 365 );
static_assert( jkx::FlagStatusMP( true, false, true, true ).x == 60 );
static_assert( jkx::FlagStatusMP( true, false, false, true ).y == 288 );
static_assert( jkx::FlagStatusMP( true, false, true, true ).y == 254 );
static_assert( jkx::FlagStatusMP( true, false, true, false ).y == 288 );
static_assert( jkx::FlagStatusMP( true, false, false, true ).red );
static_assert( !jkx::FlagStatusMP( false, true, false, true ).red );
static_assert( jkx::FlagStatusMP( true, true, true, false ).crossed );
static_assert( jkx::FlagTakeSoundMP( true, 123, 123 ) );
static_assert( !jkx::FlagTakeSoundMP( false, 123, 10122 ) );
static_assert( jkx::FlagTakeSoundMP( false, 123, 10123 ) );
