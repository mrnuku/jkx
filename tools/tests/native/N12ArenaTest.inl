// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Behavior.h"

namespace {
using jkx::droidOrder_t;
static_assert( jkx::DroidOrderJK3MP( false, true, true, 500, 300, true ) == droidOrder_t::Other );
static_assert( jkx::DroidOrderJK3MP( true, false, false, 500, 300, true ) == droidOrder_t::Other );
static_assert( jkx::DroidOrderJK3MP( true, true, true, 500, 300, true ) == droidOrder_t::Headless );
static_assert( jkx::DroidOrderJK3MP( true, true, false, 500, 500, false ) == droidOrder_t::Spin );
static_assert( jkx::DroidOrderJK3MP( true, true, false, 500, 501, true ) == droidOrder_t::Patrol );
static_assert( jkx::DroidOrderJK3MP( true, true, false, 500, 501, false ) == droidOrder_t::Run );
static_assert( jkx::DroidForwardJK3MP( droidOrder_t::Run, false, -32 ) == 64 );
static_assert( jkx::DroidForwardJK3MP( droidOrder_t::Run, true, -32 ) == 0 );
static_assert( jkx::DroidForwardJK3MP( droidOrder_t::Patrol, false, -32 ) == 0 );
static_assert( jkx::DroidForwardJK3MP( droidOrder_t::Headless, true, -32 ) == -32 );
}
