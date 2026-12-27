#include "../../../src/game/jkx/sp/hud/Storage.h"

namespace {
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
