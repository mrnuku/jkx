// Copyright (C) 2026 JKX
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
static_assert( jkx::RoffMoverJK3MP( true, false ) && jkx::RoffMoverJK3MP( false, true ) );
static_assert( !jkx::RoffMoverJK3MP( false, false ) );
static_assert( jkx::BrushRoffBytesJK3MP( true ) == 61 && jkx::BrushRoffBytesJK3MP( false ) == 24 );
static_assert( jkx::BrushRoffTrackJK3MP( 1, 50, 900, 920, 1, 0 ) );
static_assert( jkx::BrushRoffTrackJK3MP( 512, 1000, 920, 920, 0, 1 ) );
static_assert( !jkx::BrushRoffTrackJK3MP( 2, 50, 921, 920, 1, 0 ) );
static_assert( !jkx::BrushRoffTrackJK3MP( 2, 50, 900, 920, 3, 0 ) );
static_assert( !jkx::BrushRoffTrackJK3MP( 2, 50, 900, 920, 1, 2 ) );
static_assert( !jkx::RoffReceiverJK3MP( false, true, true ) && !jkx::RoffReceiverJK3MP( true, false, false ) );
static_assert( jkx::BrushRoffChangedJK3MP( 2, 1, true, 100, 100, 0 ) );
static_assert( jkx::BrushRoffChangedJK3MP( 2, 2, false, 100, 100, 0 ) );
static_assert( jkx::BrushRoffChangedJK3MP( 2, 2, true, 100, 160, 50 ) );
static_assert( !jkx::BrushRoffChangedJK3MP( 2, 2, true, 100, 116, 50 ) );
static_assert( !jkx::BrushRoffChangedJK3MP( 2, 2, true, 160, 160, 0 ) );
static_assert( !jkx::BrushRoffChangedJK3MP( 0, 0, false, 0, 0, 0 ) );
// An addressed arena prop can take SET_ANGLES without having a ROFF bank.
static_assert( jkx::ScriptPoseJK3MP( true, false ) && !jkx::RoffReceiverJK3MP( false, true, false ) );
static_assert( jkx::ScriptPoseJK3MP( false, true ) && !jkx::ScriptPoseJK3MP( false, false ) );
static_assert( jkx::NextModelFrame( 3, 5, 2 ) == 2 && jkx::ModelFramePendingSP( 2, 2, true ) );
static_assert( jkx::NextModelFrame( 2, 5, 2, true ) == 5 && jkx::NextModelFrame( 5, 5, 2 ) == 4 );
