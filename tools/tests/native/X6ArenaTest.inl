// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/hud/Overlay.h"
#include "../../../src/game/jkx/hud/Layers.h"

static_assert( jkx::ArenaSightMP( true, 0, true ) );
static_assert( jkx::ArenaSightMP( false, 1, false ) );
static_assert( !jkx::ArenaSightMP( false, 0, false ) );
static_assert( !jkx::ArenaSightMP( false, 100, true ) );
static_assert( jkx::ArenaScopeMP( true, false ) && jkx::ArenaScopeMP( false, true ) );
static_assert( !jkx::ArenaScopeMP( false, false ) );
static_assert( jkx::ShowClassicPlayer( true, false, false, 1 ) );
static_assert( !jkx::ShowClassicPlayer( true, false, true, 1 ) );
static_assert( jkx::ArenaVoteMP( false, false, false ) );
static_assert( jkx::ArenaVoteMP( false, true, false ) );
static_assert( !jkx::ArenaVoteMP( true, false, false ) );
static_assert( jkx::ArenaVoteMP( true, false, true ) );
static_assert( jkx::ArenaVoteMP( true, true, false ) );
static_assert( !jkx::ArenaVoteMP( true, true, true ) );
