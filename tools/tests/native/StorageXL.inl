// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/hud/Storage.h"

namespace {
// A two-byte accented vowel and a four-byte character between ASCII glyphs.
constexpr char storageText[] = "a\xc5\x91\xf0\x9f\x8c\x99z";
static_assert( jkx::StorageBoundary( storageText, 2 ) == 1 );
static_assert( jkx::StorageBoundary( storageText, 6 ) == 3 );
static_assert( jkx::StorageNext( storageText, 1 ) == 3 );
static_assert( jkx::StorageNext( storageText, 3 ) == 7 );
static_assert( jkx::StorageNext( storageText, 8 ) == 8 );
static_assert( jkx::StorageReplaceEnd( storageText, 8, 1, false, 1, 8 ) == -1 );
static_assert( jkx::StorageReplaceEnd( storageText, 8, 1, true, 2, 8 ) == 3 );
static_assert( jkx::StorageReplaceEnd( storageText, 8, 1, true, 3, 8 ) == -1 );
static_assert( jkx::StorageReplaceEnd( storageText, 8, 8, true, 1, 9 ) == 8 );
static_assert( jkx::StorageReplaceEnd( storageText, 8, 3, true, 0, 8 ) == -1 );

constexpr bool CheckStorageScroll( bool academy ) {
	const int rows	= jkx::StorageRows( academy );
	const int count = 3 * rows + 2;
	int		  first = 0;
	return jkx::StorageScroll( "up", academy, count, first ) && first == 0 &&
		   jkx::StorageScroll( "pagedown", academy, count, first ) && first == rows &&
		   jkx::StorageScroll( "wheelup", academy, count, first ) && first == rows - 1 &&
		   jkx::StorageScroll( "down", academy, count, first ) && first == rows &&
		   jkx::StorageScroll( "end", academy, count, first ) && first == 2 * rows + 2 &&
		   jkx::StorageScroll( "wheeldown", academy, count, first ) && first == 2 * rows + 2 &&
		   jkx::StorageScroll( "pageup", academy, count, first ) && first == rows + 2 &&
		   !jkx::StorageScroll( "tab", academy, count, first ) && first == rows + 2 &&
		   jkx::StorageScroll( "home", academy, count, first ) && first == 0 &&
		   jkx::StorageScroll( "end", academy, 0, first ) && first == 0;
}

static_assert( CheckStorageScroll( false ) && CheckStorageScroll( true ) );
static_assert( jkx::StorageThumb( true, 190, 18, 7 ) == 156 );
static_assert( jkx::StoragePick( 17, 230, false, 20, 2 ) == 2 );
static_assert( jkx::StoragePick( 18, 230, false, 20, 2 ) == 3 );
static_assert( jkx::StoragePick( 18, 190, true, 1, 0 ) == -1 );
static_assert( jkx::StoragePick( 186, 190, true, 20, 0 ) == -1 );
static_assert( jkx::StoragePick( 185, 190, true, 20, 0 ) == 10 );

constexpr bool CheckStorageCapture( ) {
	jkx::listCapture_t capture;
	capture.Begin( -1, 4, 100 );
	if ( capture.Repeat( 251 ) || capture.Repeat( 402 ) || capture.Repeat( 553 ) || capture.Repeat( 600 ) ||
		 !capture.Repeat( 601 ) || capture.nextScrollTime != 981 || capture.Repeat( 981 ) || !capture.Repeat( 982 ) ) {
		return false;
	}
	for ( unsigned now = 1200; now < 6000; now += 151 ) {
		capture.Repeat( now );
	}
	if ( capture.interval != 20 || !capture.Repeat( 8000 ) || capture.Repeat( 8000 ) ) {
		return false;
	}
	int first = 2;
	capture.Begin( 0, 40, 100 );
	capture.Drag( 40, 190, 10, first );
	if ( first != 2 ) {
		return false;
	}
	capture.Drag( 95, 190, 10, first );
	if ( first != 5 ) {
		return false;
	}
	capture.Drag( 205, 190, 10, first );
	if ( first != 10 ) {
		return false;
	}
	capture.Drag( -10, 190, 10, first );
	return first == 0;
}

static_assert( CheckStorageCapture( ) );
static_assert( jkx::StorageThumb( true, 190, 21, 5, 96 ) == 88 );
static_assert( jkx::StorageThumb( false, 230, 18, 4, 205 ) == 196 );
static_assert( !jkx::StorageNotify( false, 2, 2 ) && jkx::StorageNotify( true, 2, 2 ) );
static_assert( jkx::StorageNotify( false, -1, 0 ) && !jkx::StorageNotify( true, -1, -1 ) );
}
