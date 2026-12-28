// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/entity/TargetPolicy.h"
#include "../../../src/game/jkx/script/Association.h"

static_assert( jkx::RunnerSelection( jkx::gameVariant_t::JK2SP, false, 0 ) );
static_assert( jkx::RunnerSelection( jkx::gameVariant_t::JK3SP, false, 0 ) );
static_assert( jkx::RunnerSelection( jkx::gameVariant_t::JK3MP, false, 0 ) );
static_assert( jkx::RunnerSelection( jkx::gameVariant_t::JK2SP, true, 1 ) );
static_assert( !jkx::RunnerSelection( jkx::gameVariant_t::JK2SP, false, 1 ) );
static_assert( !jkx::RunnerSelection( jkx::gameVariant_t::JK3MP, true, 1 ) );
static_assert( !jkx::RunnerSelection( jkx::gameVariant_t::JK3SP, true, 1 ) );
static_assert( !jkx::RunnerSelection( jkx::gameVariant_t::JK2SP, true, 2 ) );
static_assert( !*jkx::RunnerCallback( false, 0, "primary", "alternate" ) );
static_assert( *jkx::RunnerCallback( false, -1, "primary", "alternate" ) == 'p' );
static_assert( *jkx::RunnerCallback( false, 1, "primary", "alternate" ) == 'a' );
static_assert( *jkx::RunnerCallback( true, 0, "replacement", "alternate" ) == 'r' );
static_assert( *jkx::RunnerCallback( true, 1, "replacement", "alternate" ) == 'r' );
static_assert( !*jkx::RunnerCallback( true, 1, "", "alternate" ) );
