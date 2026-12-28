// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ScriptSound.h"

static_assert( jkx::LocalScriptSoundJK3MP( int( jkx::ScriptSoundJK3MP( true, false, false, true, 1 ) ), 2, 2, 2 ) );
static_assert( jkx::LocalScriptSoundJK3MP( int( jkx::ScriptSoundJK3MP( false, true, false, true, 1 ) ), 2, 2, 2 ) );
static_assert( !jkx::LocalScriptSoundJK3MP( int( jkx::scriptSoundJK3MP_t::GLOBAL ), 2, 2, 2 ) );
static_assert( !jkx::LocalScriptSoundJK3MP( int( jkx::scriptSoundJK3MP_t::SKIP ), 2, 2, 2 ) );
static_assert( !jkx::LocalScriptSoundJK3MP( int( jkx::scriptSoundJK3MP_t::VOICE ), 1, 2, 1 ) );
static_assert( !jkx::LocalScriptSoundJK3MP( int( jkx::scriptSoundJK3MP_t::AUTO ), 2, 2, 1 ) );
static_assert( !jkx::LocalScriptSoundJK3MP( 255, 2, 2, 2 ) );
