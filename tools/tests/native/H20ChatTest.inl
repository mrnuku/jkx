// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/hud/Chat.h"

static_assert( jkx::AcceptChatMP( false, false ) && jkx::AcceptChatMP( true, true ) );
static_assert( !jkx::AcceptChatMP( true, false ) );
static_assert( jkx::chatSlotsJK3MP == 5 );
static_assert( jkx::ChatBreakMP( 2, 55, 52 ) == 52 );
static_assert( jkx::ChatBreakMP( 2, 55, 2 ) == 55 );
static_assert( jkx::ChatBreakMP( 2, 55, -1 ) == 55 );
static_assert( jkx::ChatTopJK3MP( false, 350, 6 ) == 272 );
static_assert( jkx::ChatTopJK3MP( true, 350, 6 ) == 397 );
static_assert( jkx::ChatTopJK3MP( true, 350, 6, 25 ) == 325 );
static_assert( jkx::ChatTopJK3MP( false, 350, 6, 25 ) == 200 );
static_assert( jkx::ChatTopJK3MP( false, 350, 2, 25, 234 ) == 192 );
static_assert( jkx::ChatTopJK3MP( true, 350, 2, 25, 234 ) == 425 );
static_assert( jkx::VoteSecondsMP( 31000, 1000 ) == 30 );
static_assert( jkx::VoteSecondsMP( 31000, 1001 ) == 29 );
static_assert( jkx::VoteSecondsMP( 31000, 30001 ) == 0 && jkx::VoteSecondsMP( 31000, 32500 ) == 0 );
static_assert( jkx::TeamChatRowsJK2MP( 0, 3000 ) == 0 );
static_assert( jkx::TeamChatRowsJK2MP( 3, 0 ) == 0 );
static_assert( jkx::TeamChatRowsJK2MP( 4, 3000 ) == 4 );
static_assert( jkx::TeamChatRowsJK2MP( 9, 3000 ) == 8 );
