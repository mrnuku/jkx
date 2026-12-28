// Copyright (C) 2026 JKX
#include "src/game/jkx/ai/DroidPain.h"
#include "src/game/jkx/jk3mp/ai/Behavior.h"

namespace {
static_assert( jkx::DroidShockDeadline( 1700 ) == 4700 );
static_assert( jkx::DroidPain( true, false, 50, 0, false, true ) == jkx::droidPain_t::Spin );
static_assert( jkx::DroidPain( true, false, 50, 0, false ) == jkx::droidPain_t::Head );
static_assert( jkx::DroidPain( false, false, 29, 0, false ) == jkx::droidPain_t::None );
static_assert( jkx::DroidWeave( true, 25.0f ) == 25.0f );
static_assert( jkx::DroidWeave( true, 0.0f ) == 0.0f );
static_assert( jkx::DroidWeave( false, 25.0f ) == 5.0f );

constexpr jkx::droidOrder_t reverseMouse = jkx::DroidOrderJK3MP( true, true, false, -1, 200, false, true );
constexpr jkx::droidOrder_t shockMouse	 = jkx::DroidOrderJK3MP( true, true, false, -1, 200, false, false, true );
static_assert( jkx::DroidForwardJK3MP( reverseMouse, true, 0 ) == -127 );
static_assert( jkx::DroidForwardJK3MP( reverseMouse, false, 0 ) == -127 );
static_assert( shockMouse == jkx::droidOrder_t::Spin && !jkx::DroidForwardJK3MP( shockMouse, true, 0 ) );
static_assert( jkx::DroidOrderJK3MP( true, false, false, -1, 200, false, true ) == jkx::droidOrder_t::Other );
static_assert( jkx::DroidOrderJK3MP( true, true, false, -1, 200, true, true ) == jkx::droidOrder_t::Patrol );
static_assert( jkx::DroidForwardJK3MP( jkx::DroidOrderJK3MP( true, true, false, -1, 300, false ), false, 0 ) == 64 );
} // namespace
