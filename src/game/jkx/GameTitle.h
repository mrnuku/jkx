#pragma once

namespace jkx {
// TITLE_UNSET covers the interval outside a campaign and unrelated SDK maps.
enum gameTitle_t {
	TITLE_UNSET,
	GAME_JK2,
	GAME_JK3
};

inline gameTitle_t ParseGameTitle( const char *name ) {
	if ( idStr::Icmp( name, "jk2" ) == 0 ) {
		return GAME_JK2;
	}
	if ( idStr::Icmp( name, "jk3" ) == 0 ) {
		return GAME_JK3;
	}
	return TITLE_UNSET;
}

inline const char *GameTitleName( gameTitle_t title ) {
	switch ( title ) {
		case GAME_JK2:
			return "jk2";
		case GAME_JK3:
			return "jk3";
		default:
			return "";
	}
}
} // namespace jkx
