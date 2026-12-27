#include "src/game/jkx/script/Motion.h"
#include "src/game/jkx/script/Association.h"
#include "src/game/jkx/sp/script/FramePolicy.h"

static_assert( jkx::PresentationRadiusSP( 0, 0 ) == 0 );
static_assert( jkx::PresentationRadiusSP( 96, 24 ) == 96 );
static_assert( jkx::PresentationRadiusSP( 0, 192.5f ) == 192.5f );
static_assert( jkx::PresentationRadiusSP( 48, 65537 ) == 48 );
static_assert( jkx::RoffEndSample( 2, false ) == 1 && jkx::RoffEndSample( 2, true ) == 2 );
static_assert( jkx::RoffNoteCount( 3, true ) == 1 && jkx::RoffNoteCount( 3, false ) == 3 );
static_assert( jkx::RoffRestart( 1, jkx::RoffLoop( "loop reset" ) ) == 2 );
static_assert( jkx::RoffRestart( 2, jkx::RoffLoop( "loop" ) ) == 2 );
static_assert( jkx::RoffRestart( 0, jkx::RoffLoop( "loop" ) ) == 1 );
static_assert( !jkx::RoffClientCues( true, false, false ) && jkx::RoffClientCues( false, false, false ) );
static_assert( jkx::RoffReceiverJK3MP( true, true, false ) && jkx::RoffReceiverJK3MP( true, false, true ) );
static_assert( !jkx::RoffReceiverJK3MP( false, true, true ) && !jkx::RoffReceiverJK3MP( true, false, false ) );
// An addressed arena prop can take SET_ANGLES without having a ROFF bank.
static_assert( jkx::ScriptPoseJK3MP( true, false ) && !jkx::RoffReceiverJK3MP( false, true, false ) );
static_assert( jkx::ScriptPoseJK3MP( false, true ) && !jkx::ScriptPoseJK3MP( false, false ) );
static_assert( jkx::NextModelFrame( 3, 5, 2 ) == 2 && jkx::ModelFramePendingSP( 2, 2, true ) );
static_assert( jkx::NextModelFrame( 2, 5, 2, true ) == 5 && jkx::NextModelFrame( 5, 5, 2 ) == 4 );
