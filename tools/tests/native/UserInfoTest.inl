// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/UserInfo.h"

static_assert( !jkx::ValidUserInfoTextMP( "a;b", false, 0 ) );
static_assert( !jkx::ValidUserInfoTextMP( "a\"b", false, 0 ) );
static_assert( jkx::ValidUserInfoTextMP( "a;b", true, 0 ) );
static_assert( !jkx::ValidUserInfoTextMP( "a\rb", true, jkx::userInfoControlJK3MP ) );
static_assert( !jkx::ValidUserInfoTextMP( "a\\b", true, jkx::userInfoSlashJK3MP ) );
static_assert( !jkx::ValidUserInfoTextMP( "\xc3\xa9", true, jkx::userInfoExtendedJK3MP ) );
static_assert( jkx::ValidUserInfoTextMP( "\xc3\xa9", true, 25165823 ) );

static bool CheckUserInfoMP( ) {
	char name[ jkx::netNameBytesMP ];
	jkx::ClientCleanNameMP( "^1^0^8", name );
	if ( strcmp( name, "Padawan" ) ) {
		return false;
	}
	jkx::ClientCleanNameMP( "  ^0Kyle    ^8 ^2Katarn^", name );
	if ( strcmp( name, "Kyle   ^2Katarn" ) ) {
		return false;
	}
	jkx::ClientCleanNameMP( "^1^2abcdefghijklmnopqrstuvwxyzaaaaa\xc3\xa9", name );
	return !strcmp( name, "^1^2abcdefghijklmnopqrstuvwxyzaaaaa" );
}
