// Copyright (C) 2026 JKX
#include "src/tools/q3converter/Q3TargetMusic.h"

static_assert( q3converter::ArenaScoreFormat( 1152, 3, 2, 44100 ) );
static_assert( !q3converter::ArenaScoreFormat( 0, 3, 2, 44100 ) );
static_assert( !q3converter::ArenaScoreFormat( 1152, 2, 2, 44100 ) );
static_assert( !q3converter::ArenaScoreFormat( 1152, 3, 1, 44100 ) );
static_assert( !q3converter::ArenaScoreFormat( 1152, 3, 2, 48000 ) );

constexpr bool MusicKeyMatches( const char *actual, const char *expected ) {
	while ( *actual && *actual == *expected ) {
		++actual;
		++expected;
	}
	return *actual == *expected;
}

static_assert( MusicKeyMatches( q3converter::TargetMusicBinding( 0, true, false, false ).key, "snd_level_music" ) );
static_assert( MusicKeyMatches( q3converter::TargetMusicBinding( 0, false, true, true ).key, "snd_level_music" ) );
static_assert( MusicKeyMatches( q3converter::TargetMusicBinding( 1, false, false, false ).key, "s_shader" ) );
static_assert( MusicKeyMatches( q3converter::TargetMusicBinding( 1, false, true, true ).key, "music_dynamic" ) );
static_assert( q3converter::TargetMusicBinding( 0, false, true, false ).dynamicFlag );
static_assert( q3converter::TargetMusicBinding( 0, false, true, false ).profile );
static_assert( !q3converter::TargetMusicBinding( 0, true, true, true ).profile );
static_assert( !q3converter::TargetMusicBinding( 0, true, true, true ).dynamicFlag );
static_assert( MusicKeyMatches( q3converter::TargetMusicBinding( 0, true, true, true ).key, "snd_level_music" ) );
static_assert( !q3converter::TargetMusicBinding( 1, false, true, false ).dynamicFlag );
static_assert( q3converter::TargetMusicBinding( 1, false, true, true ).profile );
static_assert( !q3converter::ParseTargetMusic( "  " ).intro[ 0 ] );
static_assert( q3converter::ParseTargetMusic( "kejim_base" ).loop[ 0 ] == '\0' );
static_assert( q3converter::ParseTargetMusic( " music/a.mp3   music/b.wav ignored" ).loop[ 6 ] == 'b' );
static_assert( q3converter::ParseTargetMusic( "music/a /* skip */ music/b" ).loop[ 7 ] == '\0' );
static_assert( q3converter::ParseTargetMusic( "music/a // comment" ).loop[ 0 ] == '\0' );
static_assert( q3converter::ParseTargetMusic( "\"music/a b\" music/c" ).intro[ 8 ] == 'b' );
static_assert(
	q3converter::ParseTargetMusic( "123456789012345678901234567890123456789012345678901234567890123456 second" )
		.loop[ 0 ] == 's' );
