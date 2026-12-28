// Copyright (C) 2026 JKX
#pragma once
#include "../GameVariant.h"
#include "../../mp/Moderation.h"

class idDict;

namespace jkx {
constexpr int netNameBytesMP = 36;

// Both ClientCleanName implementations reserve one byte for the terminator.
// Keep native UTF-8 characters and colour escapes whole at that boundary.
inline void ClientCleanNameMP( const char *input, char ( &name )[ netNameBytesMP ] ) {
	char text[ MP_MOD_NAME_BYTES ];
	MPModCleanText( input, text, sizeof( text ), MP_MOD_NAME_VISIBLE_MAX );
	int length = 0;
	int spaces = 0;
	for ( const char *at = text; *at; ) {
		const int escape = MPModNameEscapeLength( at );
		if ( escape ) {
			// Raven's ColorIndex wraps every eight entries, including ^8.
			if ( ( ( at[ 1 ] - '0' ) & 7 ) == 0 ) {
				at += escape;
				continue;
			}
		} else if ( *at == ' ' ) {
			if ( ++spaces > 3 ) {
				++at;
				continue;
			}
		} else {
			spaces = 0;
		}
		unsigned int code  = 0;
		const int	 bytes = escape ? escape : MPModUtf8Decode( at, code );
		if ( bytes <= 0 || length + bytes >= netNameBytesMP ) {
			break;
		}
		for ( int i = 0; i < bytes; ++i ) {
			name[ length++ ] = *at++;
		}
	}
	name[ length ] = '\0';
	// The byte boundary may leave a colour with no following character,
	// or a space at the end. Keep retained identities stable on the next edit.
	MPModCleanText( name, name, sizeof( name ), MP_MOD_NAME_VISIBLE_MAX );
	if ( !MPModTextShows( name ) ) {
		constexpr char fallback[] = "Padawan";
		for ( int i = 0; i < int( sizeof( fallback ) ); ++i ) {
			name[ i ] = fallback[ i ];
		}
	}
}

// Keep Q4's first underscore. Subsequent conflicts need distinct endings
// even if the submitted name already fills every byte with underscores.
inline void AlternateNameMP( const char *base, int attempt, char ( &name )[ netNameBytesMP ] ) {
	char suffix[ 16 ] = "_";
	if ( attempt > 1 ) {
		MPModPrintf( suffix, sizeof( suffix ), "_%d", attempt );
	}
	const int reserve = static_cast<int>( strlen( suffix ) );
	MPModCleanText( base, name, netNameBytesMP - reserve, MP_MOD_NAME_VISIBLE_MAX - reserve );
	memcpy( name + strlen( name ), suffix, reserve + 1 );
}

// Preserve OpenJK's original bit numbers. The transport already owns key
// uniqueness, rate, snapshots and framing. Item prediction is local to JKX.
constexpr int userInfoSizeJK3MP		= 1 << 21;
constexpr int userInfoSlashJK3MP	= 1 << 22;
constexpr int userInfoExtendedJK3MP = 1 << 23;
constexpr int userInfoControlJK3MP	= 1 << 24;

constexpr bool ValidUserInfoTextMP( const char *text, bool academy, int mask ) {
	for ( ; *text; ++text ) {
		if ( ( *text == '"' || *text == ';' ) && ( !academy || ( mask & userInfoControlJK3MP ) ) ) {
			return false;
		}
		if ( academy && ( ( ( mask & userInfoSlashJK3MP ) && *text == '\\' ) ||
						  ( ( mask & userInfoExtendedJK3MP ) && static_cast<unsigned char>( *text ) >= 128 ) ||
						  ( ( mask & userInfoControlJK3MP ) && ( *text == '\n' || *text == '\r' ) ) ) ) {
			return false;
		}
	}
	return true;
}

bool ValidateUserInfoMP( gameVariant_t variant, const idDict &info );
bool CleanUserNameMP( idDict &info );
} // namespace jkx
