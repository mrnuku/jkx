// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/script/Orders.h"
#include "src/game/jkx/ai/Locomotion.h"

static_assert( !jkx::KeepScriptEnemySP( false, true, true ) );
static_assert( jkx::KeepScriptEnemySP( true, true, true ) );
static_assert( !jkx::KeepScriptEnemySP( true, false, true ) );
static_assert( !jkx::KeepScriptEnemySP( true, true, false ) );
static_assert( !jkx::ScriptWalkSP( true, true ) && jkx::ScriptWalkSP( true, false ) );
static_assert( !jkx::ScriptWalkSP( false, false ) );
static_assert( jkx::SuspendStanceSP( true, true ) );
static_assert( !jkx::SuspendStanceSP( false, true ) && !jkx::SuspendStanceSP( true, false ) );
static_assert( jkx::ScriptMarchReadSP( false, true, true, -1 ) == 129 );
static_assert( jkx::ScriptMarchReadSP( true, true, true, -1 ) == 145 );
static_assert( jkx::ScriptMarchReadSP( true, false, false, 1 ) == 0 );
static_assert( jkx::ScriptCommandByte( -129 ) == 127 && jkx::ScriptCommandByte( 256 ) == 0 );
