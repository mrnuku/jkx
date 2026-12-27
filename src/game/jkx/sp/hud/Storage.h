#pragma once

namespace jkx {
constexpr int StorageFirst = 16;

constexpr int StorageRows( bool academy ) {
	return academy ? 11 : 14;
}

constexpr int StorageLimit( int count, bool academy ) {
	return count > StorageRows( academy ) ? count - StorageRows( academy ) : 0;
}

constexpr int StorageThumb( bool academy, int height, int count, int first ) {
	const int limit = StorageLimit( count, academy );
	return 17 + ( limit ? first * ( height - 50 ) / limit : 0 );
}

// ReadSaveDirectory keeps auto out of the list. Only Resume Mission
// can select it. Saving always allocates a fresh slot.
constexpr bool StorageEnabled( int row, bool academy, bool saving, bool selected, bool resume ) {
	switch ( row ) {
		case 1:
			return saving;
		case 2:
			return true;
		case 4:
			return saving || selected;
		case 5:
			return selected;
		case 6:
			return !saving && resume;
		case 8:
			return academy;
		default:
			return false;
	}
}

constexpr bool StorageDoubleClick( bool saving, int previous, int current, int elapsed ) {
	return !saving && current >= 0 && current == previous && elapsed >= 0 && elapsed < 300;
}
}
