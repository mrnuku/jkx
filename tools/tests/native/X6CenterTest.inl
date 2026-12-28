// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/hud/CenterPrint.h"
#include "src/game/jkx/sp/camera/Interface.h"

namespace {
constexpr char centerSentence[] = "123456789012345678901234567890123456789012345 wordword\nX";
static_assert( jkx::CenterLineMP( centerSentence, false ).length == 50 );
static_assert( jkx::CenterLineMP( centerSentence, false ).advance == 55 );
static_assert( jkx::CenterLineMP( centerSentence, true ).length == 45 );
static_assert( jkx::CenterLineMP( centerSentence, true ).advance == 46 );
static_assert( jkx::CenterLineMP( "\n", true ).advance == 1 );
static_assert( jkx::CenterLineCountMP( centerSentence, true ) == 3 );
static_assert( jkx::CenterLineCountMP( centerSentence, false ) == 2 );
static_assert( jkx::CenterTextBytes( "one\xc3\xa9", 5 ) == 3 );
static_assert( jkx::CenterTextBytes( "one\xc3\xa9", 6 ) == 5 );
static_assert( jkx::ExitViewYSP( false ) == 456 && jkx::ExitViewYSP( true ) == 412 );
static_assert( jkx::DuelStartNoticeMP( 2, 2, 2000, 0 ) );
static_assert( !jkx::DuelStartNoticeMP( 0, 2, 2000, 0 ) && !jkx::DuelStartNoticeMP( 2, 2, 0, 0 ) );
static_assert( jkx::TokenSectionMP( true, true )[ 3 ] == 'S' && jkx::TokenSectionMP( true, false )[ 3 ] == 'I' );
static_assert( jkx::TokenSectionMP( false, true )[ 0 ] == 'S' && jkx::TokenSectionMP( false, false )[ 0 ] == 'I' );
}
