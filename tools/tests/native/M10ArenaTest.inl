// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ScriptSound.h"

static_assert( jkx::ScriptSoundJK3MP( true, false, false, true, 1 ) == jkx::scriptSoundJK3MP_t::VOICE );
static_assert( jkx::ScriptSoundJK3MP( false, true, false, true, 1 ) == jkx::scriptSoundJK3MP_t::AUTO );
static_assert( jkx::ScriptSoundJK3MP( true, false, false, false, 2 ) == jkx::scriptSoundJK3MP_t::SKIP );
static_assert( jkx::ScriptSoundJK3MP( false, true, false, false, 2 ) == jkx::scriptSoundJK3MP_t::SKIP );
static_assert( jkx::ScriptSoundJK3MP( false, false, false, true, 2 ) == jkx::scriptSoundJK3MP_t::GLOBAL );
static_assert( jkx::ScriptSoundJK3MP( false, false, true, false, 2 ) == jkx::scriptSoundJK3MP_t::GLOBAL );
static_assert( jkx::ScriptSoundJK3MP( false, false, false, false, 1 ) == jkx::scriptSoundJK3MP_t::AUTO );
static_assert( *jkx::CenterPrintJK3MP( "!literal" ) == 'l' );
static_assert( *jkx::CenterPrintJK3MP( "@key" ) == '@' );
static_assert( !jkx::CenterPrintJK3MP( "debug" ) );
