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
}
