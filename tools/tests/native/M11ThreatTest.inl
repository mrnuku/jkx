// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/script/ScoreThreat.h"

static_assert( jkx::MusicBattleSP( false, false, true, true, false, false, true ) );
static_assert( !jkx::MusicBattleSP( true, false, true, true, false, true, false ) );
static_assert( !jkx::MusicBattleSP( false, true, false, false, false, true, false ) );
static_assert( !jkx::MusicBattleSP( false, false, true, true, true, false, false ) );
static_assert( !jkx::MusicBattleSP( false, false, true, false, false, false, false ) );
static_assert( !jkx::MusicBattleSP( false, false, true, false, false, true, true ) );
static_assert( jkx::MusicBattleSP( false, true, true, false, false, true, false ) );
static_assert( jkx::MusicRangeSP( 0, 20000, 1048576 ) == jkx::musicRange_t::Battle );
static_assert( jkx::MusicRangeSP( 0, 20000, 1048577 ) == jkx::musicRange_t::Trace );
static_assert( jkx::MusicRangeSP( 0, 20000, 4194304 ) == jkx::musicRange_t::Trace );
static_assert( jkx::MusicRangeSP( 0, 20000, 4194305 ) == jkx::musicRange_t::Outside );
static_assert( jkx::MusicRangeSP( 1, 20000, 4194305 ) == jkx::musicRange_t::Battle );
