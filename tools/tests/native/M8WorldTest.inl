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
