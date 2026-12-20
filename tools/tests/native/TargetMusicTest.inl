#include "src/tools/q3converter/Q3TargetMusic.h"

static_assert( q3converter::ParseTargetMusic( "kejim_base" ).loop[ 0 ] == '\0' );
static_assert( q3converter::ParseTargetMusic( " music/a.mp3   music/b.wav ignored" ).loop[ 6 ] == 'b' );
static_assert( q3converter::ParseTargetMusic( "music/a /* skip */ music/b" ).loop[ 7 ] == '\0' );
static_assert( q3converter::ParseTargetMusic( "music/a // comment" ).loop[ 0 ] == '\0' );
static_assert( q3converter::ParseTargetMusic( "\"music/a b\" music/c" ).intro[ 8 ] == 'b' );
static_assert(
	q3converter::ParseTargetMusic( "123456789012345678901234567890123456789012345678901234567890123456 second" )
		.loop[ 0 ] == 's' );
