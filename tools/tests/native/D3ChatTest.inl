// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ArenaChat.h"

static_assert( !jkx::ArenaChatRecipientMP( jkx::gameVariant_t::JK2MP, true, false, true, false ) );
static_assert( jkx::ArenaChatRecipientMP( jkx::gameVariant_t::JK2MP, true, false, true, true ) );
static_assert( jkx::ArenaChatRecipientMP( jkx::gameVariant_t::JK3MP, true, false, true, false ) );
static_assert( !jkx::ArenaChatRecipientMP( jkx::gameVariant_t::JK3MP, false, true, true, false ) );
static_assert( jkx::ArenaChatRecipientMP( jkx::gameVariant_t::JK3MP, false, true, true, true ) );
static_assert( jkx::ArenaChatRecipientMP( jkx::gameVariant_t::JK3MP, false, true, false, true ) );
static_assert( jkx::ArenaOrderMP( -1 ) == nullptr && jkx::ArenaOrderMP( 7 ) == nullptr );
static_assert( jkx::ArenaOrderMP( jkx::ARENA_TELL_TEXT ) == nullptr );
static_assert( jkx::ArenaOrderMP( 0 )[ 0 ] == 'h' && jkx::ArenaOrderMP( 6 )[ 0 ] == 'r' );
static_assert( jkx::ArenaTellEchoMP( false, false, false ) );
static_assert( !jkx::ArenaTellEchoMP( false, true, false ) );
static_assert( !jkx::ArenaTellEchoMP( false, false, true ) );
static_assert( jkx::ArenaTellEchoMP( true, true, false ) );
