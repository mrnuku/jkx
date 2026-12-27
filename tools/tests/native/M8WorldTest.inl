#include "src/game/jkx/entity/Placement.h"
#include "src/game/jkx/sp/script/FramePolicy.h"

static_assert( jkx::UseScriptContents( jkx::gameVariant_t::JK2SP, false, false, false, 1 ) );
static_assert( jkx::UseScriptContents( jkx::gameVariant_t::JK3SP, false, false, false, 100 ) );
static_assert( jkx::UseScriptContents( jkx::gameVariant_t::JK3MP, false, false, false, 100 ) );
static_assert( !jkx::UseScriptContents( jkx::gameVariant_t::JK3MP, true, false, false, 100 ) );
static_assert( !jkx::UseScriptContents( jkx::gameVariant_t::JK2MP, false, false, false, 100 ) );
static_assert( !jkx::UseScriptContents( jkx::gameVariant_t::JK3MP, false, false, true, 100 ) );
static_assert( !jkx::UseScriptContents( jkx::gameVariant_t::JK3SP, false, true, false, 100 ) );
static_assert( !jkx::UseScriptContents( jkx::gameVariant_t::JK2SP, false, false, false, 0 ) );

static_assert( jkx::ModelFramePendingSP( 1, 4, false ) );
static_assert( jkx::ModelFramePendingSP( 4, 1, false ) );
static_assert( jkx::ModelFramePendingSP( jkx::SetAnimFrame( 1, 1, 4, 7 ), 4, true ) );
static_assert( !jkx::ModelFramePendingSP( 4, 4, false ) );

// Manual switch frames suspend ENDFRAME even when a seek reaches the
// endpoint. On release the next tick completes before wrapping the loop.
static_assert( jkx::ModelFrameTickSP( 2, 1, 4, false, true ).frame == 2 );
static_assert( jkx::ModelFrameTickSP( 4, 1, 4, true, true ).suspended );
static_assert( !jkx::ModelFrameTickSP( 4, 1, 4, true, true ).complete );
static_assert( jkx::ModelFrameTickSP( 4, 1, 4, true, false ).complete );
static_assert( jkx::ModelFrameTickSP( 4, 1, 4, true, false ).frame == 1 );
static_assert( jkx::ModelFrameTickSP( 2, 4, 1, false, false ).frame == 1 );
static_assert( !jkx::ModelFrameTickSP( 2, 4, 1, false, false ).complete );
