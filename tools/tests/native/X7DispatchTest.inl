// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ArenaChat.h"

static_assert( jkx::ArenaChatMP( jkx::gameVariant_t::JK2MP ) && jkx::ArenaChatMP( jkx::gameVariant_t::JK3MP ) );
static_assert( !jkx::ArenaChatMP( jkx::gameVariant_t::JK2SP ) && !jkx::ArenaChatMP( jkx::gameVariant_t::JK3SP ) );
static_assert( !jkx::ArenaChatMP( jkx::gameVariant_t::NONE ) );
static_assert( jkx::ChatViewSlotMP( 3, false, 0 ) == 3 );
static_assert( jkx::ChatViewSlotMP( 3, true, 3 ) == 3 );
static_assert( jkx::ChatViewSlotMP( 3, true, 0 ) == 0 );
static_assert( jkx::ChatViewSlotMP( 3, true, -1 ) == -1 );
static_assert( jkx::ChatPrefixBytesMP( "abc", 3, 3 ) == 3 );
static_assert( jkx::ChatPrefixBytesMP( "a^2b", 4, 2 ) == 1 );
static_assert( jkx::ChatPrefixBytesMP( "a\xC3\xA9!", 4, 2 ) == 1 );
static_assert( jkx::ChatPrefixBytesMP( "a\xC3\xA9!", 4, 3 ) == 3 );

static constexpr bool CheckChatEscapesMP( ) {
	char line[] = "\x19^2\x19\x19Hi\x19";
	jkx::RemoveChatEscapeMP( line );
	return line[ 0 ] == '^' && line[ 1 ] == '2' && line[ 2 ] == 'H' && line[ 3 ] == 'i' && !line[ 4 ];
}

static_assert( CheckChatEscapesMP( ) );
