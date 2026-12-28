// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/script/Motion.h"

static_assert( jkx::ScriptTravelTime( 0.0f ) == 1 && jkx::ScriptTravelTime( 0.351f ) == 351 );
static_assert( jkx::RoffEndSample( 60, false ) == 59 && jkx::RoffEndSample( 60, true ) == 60 );
static_assert( jkx::RoffNoteCount( 3, true ) == 1 && jkx::RoffNoteCount( 3, false ) == 3 );
static_assert( jkx::RoffNoteCount( 0, true ) == 0 && jkx::RoffNoteCount( 0, false ) == 0 );
static_assert( jkx::RoffTranslate( true, false ) && !jkx::RoffTranslate( true, true ) );
static_assert( !jkx::RoffTranslate( false, false ) && !jkx::RoffTranslate( false, true ) );
static_assert( jkx::RoffTrackValid( 512, 50 ) && jkx::RoffTrackValid( 2, 1000 ) );
static_assert( jkx::RoffTrackValid( 1, 50, true ) && !jkx::RoffTrackValid( 1, 50, false ) );
static_assert( !jkx::RoffTrackValid( 0, 50, true ) && jkx::RoffEndSample( 1, true ) == 1 );
static_assert( !jkx::RoffTrackValid( 513, 50 ) && !jkx::RoffTrackValid( 2, 49 ) );
static_assert( jkx::RoffLoop( "loop" ) == 1 && jkx::RoffLoop( "loop reset" ) == 2 );
static_assert( jkx::RoffLoop( "looping" ) == 0 && jkx::RoffLoop( "LOOP" ) == 0 && jkx::RoffLoop( "" ) == 0 );
