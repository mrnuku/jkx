// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/Placement.h"
#include "src/game/jkx/sp/script/FramePolicy.h"

static_assert( jkx::UseScriptContents( jkx::gameVariant_t::JK2SP, false, false, false, 1 ) );
static_assert( jkx::UseScriptContents( jkx::gameVariant_t::JK3SP, false, false, false, 100 ) );
static_assert( jkx::UseScriptContents( jkx::gameVariant_t::JK3MP, false, false, false, 100 ) );
static_assert( jkx::UseScriptContents( jkx::gameVariant_t::JK3MP, true, false, false, 100 ) );
static_assert( !jkx::ScriptPlacement( jkx::gameVariant_t::JK3MP, true ) );
static_assert( jkx::ScriptHullJK3MP( false, 0, 8, false ) == 0 );
static_assert( jkx::ScriptHullJK3MP( true, 0, 8, false ) == 1 );
static_assert( jkx::ScriptHullJK3MP( true, 0, 8, true ) == 5 );
static_assert( jkx::ScriptContentsJK3MP( jkx::ScriptHullJK3MP( true, 8, 8, true ), 8, 16 ) == 8 );
static_assert( jkx::ScriptContentsJK3MP( jkx::ScriptHullJK3MP( true, 16, 8, false ), 8, 16 ) == 16 );
static_assert( !jkx::UseScriptContents( jkx::gameVariant_t::JK2MP, false, false, false, 100 ) );
static_assert( !jkx::UseScriptContents( jkx::gameVariant_t::JK3MP, false, false, true, 100 ) );
static_assert( !jkx::UseScriptContents( jkx::gameVariant_t::JK3SP, false, true, false, 100 ) );
static_assert( !jkx::UseScriptContents( jkx::gameVariant_t::JK2SP, false, false, false, 0 ) );

static_assert( jkx::ModelFramePendingSP( 1, 4, false ) );
static_assert( jkx::ModelFramePendingSP( 4, 1, false ) );
static_assert( jkx::ModelFramePendingSP( jkx::SetAnimFrame( 1, 1, 4, 7 ), 4, true ) );
static_assert( !jkx::ModelFramePendingSP( 4, 4, false ) );

// The ore cart has 22 samples. Its two authored ranges share 11 and
// the second ENDFRAME is one past the last GLA sample.
static_assert( jkx::ModelFrameValidSP( 2, 22, 22, true ) );
static_assert( !jkx::ModelFrameValidSP( 3, 22, 22, true ) );
static_assert( !jkx::ModelFrameValidSP( 2, 22, 22, false ) );
static_assert( !jkx::ModelFrameValidSP( 2, 23, 22, true ) );
static_assert( !jkx::RootFrameCompleteSP( 9, 11 ) && jkx::RootFrameCompleteSP( 10, 11 ) );
static_assert( !jkx::RootFrameCompleteSP( 20, 22 ) && jkx::RootFrameCompleteSP( 21, 22 ) );

// Manual switch frames suspend ENDFRAME even when a seek reaches the
// endpoint. On release the next tick completes before wrapping the loop.
static_assert( jkx::ModelFrameTickSP( 2, 1, 4, false, true ).frame == 2 );
static_assert( jkx::ModelFrameTickSP( 4, 1, 4, true, true ).suspended );
static_assert( !jkx::ModelFrameTickSP( 4, 1, 4, true, true ).complete );
static_assert( jkx::ModelFrameTickSP( 4, 1, 4, true, false ).complete );
static_assert( jkx::ModelFrameTickSP( 4, 1, 4, true, false ).frame == 1 );
static_assert( jkx::ModelFrameTickSP( 2, 4, 1, false, false ).frame == 1 );
static_assert( !jkx::ModelFrameTickSP( 2, 4, 1, false, false ).complete );
