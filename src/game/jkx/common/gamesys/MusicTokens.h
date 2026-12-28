// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
struct targetMusicTracks_t {
	char intro[ 64 ];
	char loop[ 64 ];
};

// CG_StartMusic reads exactly two COM_Parse tokens into MAX_QPATH buffers.
// Consume the entire token even when only the first 63 bytes fit.
constexpr const char *ReadMusicToken( const char *text, char ( &token )[ 64 ] ) {
	for ( ;; ) {
		while ( *text && *text <= ' ' ) {
			++text;
		}
		if ( text[ 0 ] == '/' && text[ 1 ] == '/' ) {
			while ( *text && *text != '\n' ) {
				++text;
			}
		} else if ( text[ 0 ] == '/' && text[ 1 ] == '*' ) {
			text += 2;
			while ( *text && !( text[ 0 ] == '*' && text[ 1 ] == '/' ) ) {
				++text;
			}
			if ( *text ) {
				text += 2;
			}
		} else {
			break;
		}
	}
	const bool quoted = *text == '"';
	if ( quoted ) {
		++text;
	}
	int length = 0;
	while ( *text && ( quoted ? *text != '"' : *text > ' ' ) ) {
		if ( length < 63 ) {
			token[ length++ ] = *text;
		}
		++text;
	}
	token[ length ] = '\0';
	return quoted && *text ? text + 1 : text;
}

constexpr targetMusicTracks_t ParseTargetMusic( const char *music ) {
	targetMusicTracks_t tracks = { };
	const char		   *next   = ReadMusicToken( music, tracks.intro );
	ReadMusicToken( next, tracks.loop );
	return tracks;
}

// S_StartBackgroundTrack repeats the intro if no loop was supplied.
constexpr const char *MusicLoopTrack( const targetMusicTracks_t &tracks ) {
	return tracks.loop[ 0 ] ? tracks.loop : tracks.intro;
}
} // namespace jkx
