// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/PushPolicy.h"

static_assert( jkx::PushFlightJK3MP( jkx::pushReceiver_t::JumpPad, true, false ) );
static_assert( jkx::PushFlightJK3MP( jkx::pushReceiver_t::JumpPad, false, true ) );
static_assert( jkx::PushFlightJK3MP( jkx::pushReceiver_t::Linear, false, false ) );
static_assert( !jkx::PushFlightJK3MP( jkx::pushReceiver_t::Linear, true, false ) );
static_assert( !jkx::PushFlightJK3MP( jkx::pushReceiver_t::Linear, false, true ) );
static_assert( jkx::PushFlightJK3MP( jkx::pushReceiver_t::Target, false, true ) );
static_assert( !jkx::PushFlightJK3MP( jkx::pushReceiver_t::Target, true, false ) );
// Academy predicts the ordinary pad path even on a LINEAR brush.
static_assert( jkx::PushJumpPadMP( jkx::GAME_JK3, 4, true ) && !jkx::PushJumpPadMP( jkx::GAME_JK3, 4, false ) );
