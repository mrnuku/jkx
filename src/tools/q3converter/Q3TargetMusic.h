#pragma once

namespace q3converter {
// Raven's MP3_IsValid requests stereo music. minimp3 returns 16-bit PCM.
constexpr bool ArenaScoreFormat( int frames, int layer, int channels, int rate ) {
	return frames > 0 && layer == 3 && channels == 2 && rate == 44100;
}

struct targetMusicTracks_t {
	char intro[ 64 ];
	char loop[ 64 ];
};

struct targetMusicBinding_t {
	const char *key;
	bool		dynamicFlag;
	bool		profile;
};

// The world music owner starts the track after level setup. Never let
// idEntity::Spawn play it as an ordinary ambient sound via s_shader.
constexpr targetMusicBinding_t TargetMusicBinding( int entity, bool mp, bool dynamic, bool compound ) {
	if ( entity == 0 ) {
		return { "snd_level_music", dynamic && !mp, dynamic && !mp };
	}
	return { dynamic ? "music_dynamic" : "s_shader", false, dynamic && compound };
}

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
} // namespace q3converter
