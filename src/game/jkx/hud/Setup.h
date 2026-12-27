#pragma once

namespace jkx {
// PC menus index r_mode differently from native Q4. Never interpret
// the desktop or a custom widescreen size as an entry in the PC list.
struct videoSize_t {
	int mode;
	int width;
	int height;
};

constexpr videoSize_t setupModes[] = { { 3, 640, 480 },	  { 4, 800, 600 },	  { 5, 960, 720 },
									   { 6, 1024, 768 },  { 7, 1152, 864 },	  { 8, 1280, 1024 },
									   { 9, 1600, 1200 }, { 10, 2048, 1536 }, { 12, 2400, 600 } };

constexpr int SetupMode( int width, int height ) {
	for ( const videoSize_t &size : setupModes ) {
		if ( size.width == width && size.height == height ) {
			return size.mode;
		}
	}
	return -1;
}

struct videoDraft_t {
	int preset;
	int mode;
	int fullscreen;
	int picmip;
	int filter;
	int width;
	int height;

	constexpr bool Changed( const videoDraft_t &before ) const {
		return mode != before.mode || fullscreen != before.fullscreen || picmip != before.picmip ||
			   filter != before.filter;
	}

	// UI_Update sets full screen and 800x600 for High, 640x480 for
	// Normal and both Fast profiles. Custom leaves the individual rows.
	constexpr void Preset( int value ) {
		preset = value;
		if ( value >= 0 && value < 4 ) {
			fullscreen = 1;
			mode	   = value == 0 ? 4 : 3;
			picmip	   = value;
			filter	   = value >= 2 ? 1 : 0;
		}
	}
};

constexpr int		  SetupRows			 = 63;
constexpr const char *setupLanguages[]	 = { "english", "french",	 "german",	  "spanish",  "italian",
											 "polish",	"russian",	 "brazilian", "czech",	  "hungarian",
											 "turkish", "ukrainian", "korean",	  "japanese", "chinese" };
constexpr int		  SetupLanguageCount = sizeof( setupLanguages ) / sizeof( setupLanguages[ 0 ] );

// Menu_SetNextCursorItem follows itemDef order. The stable row numbers
// describe actions, independent of where a title puts them on the page.
constexpr int SetupFocusStep( const int *order, int count, int current, int direction ) {
	int best = -1;
	int wrap = -1;
	for ( int i = 0; i < count; ++i ) {
		if ( order[ i ] < 0 ) {
			continue;
		}
		if ( wrap < 0 || ( order[ i ] - order[ wrap ] ) * direction < 0 ) {
			wrap = i;
		}
		if ( current >= 0 && current < count && order[ current ] >= 0 &&
			 ( order[ i ] - order[ current ] ) * direction > 0 &&
			 ( best < 0 || ( order[ i ] - order[ best ] ) * direction < 0 ) ) {
			best = i;
		}
	}
	return best >= 0 ? best : wrap;
}

// UI_DrawGLInfo places the SP extensions below a separate format
// line. Both PC arena builds instead wrap pairs of names per line.
constexpr int DriverRows( bool multiplayer, int height ) {
	if ( multiplayer ) {
		return height < 45 ? 0 : 1 + ( height - 45 ) / 11;
	}
	return height < 60 ? 0 : 1 + ( height - 60 ) / 16;
}

constexpr bool SetupPredicate( int value, int include, int exclude ) {
	const int bit = value >= 0 && value <= 9 ? 1 << value : 0;
	return ( !include || ( include & bit ) ) && !( exclude & bit );
}

enum class setupRoute_t {
	NONE,
	TAB,
	PAUSE,
	BACK
};

struct setupTail_t {
	setupRoute_t route;
	int			 row;
	bool		 afterCue;
};

struct setupPage_t {
	bool		modified;
	setupTail_t deferred;

	// Script_Defer saves the item and only the unexecuted tail of the action.
	constexpr bool Defer( setupRoute_t route, int row, bool warning, bool afterCue ) {
		if ( !modified || !warning || page == 7 ) {
			return false;
		}
		deferred = { route, row, afterCue };
		page	 = 7;
		focus	 = -1;
		return true;
	}

	constexpr setupTail_t TakeDeferred( bool resume ) {
		const setupTail_t tail = deferred;
		deferred			   = { };
		modified			   = false;
		video				   = original;
		page				   = 1;
		focus				   = -1;
		return resume ? tail : setupTail_t{ };
	}

	bool driver;
	bool driverFocus;

	constexpr bool DriverDone( bool pointer, bool hit, bool enter ) const {
		return driver && ( pointer ? hit : enter && driverFocus );
	}

	int			 language;
	int			 originalLanguage;
	bool		 censored;
	int			 page;
	int			 focus;
	videoDraft_t original;
	videoDraft_t video;

	constexpr bool Visible( int row, bool academy, bool multiplayer ) const {
		if ( row < 0 || !page || page == 7 ) {
			return false;
		}
		if ( row <= 5 ) {
			return true;
		}
		if ( row == 34 ) {
			return academy && !multiplayer;
		}
		if ( page == 5 ) {
			return row >= 11 && row <= 16 && ( row != 13 || ( academy && multiplayer ) );
		}
		if ( page == 6 ) {
			return row >= 30 && row <= 33;
		}
		if ( page == 2 ) {
			if ( row == 27 ) {
				return !academy;
			}
			if ( row == 38 || row == 41 ) {
				return !multiplayer;
			}
			if ( row == 42 || row == 43 ) {
				return academy && !multiplayer;
			}
			return row >= 35 && row <= 40;
		}
		if ( page == 4 ) {
			if ( row == 54 ) {
				return multiplayer && language != originalLanguage;
			}
			if ( row == 55 ) {
				return academy;
			}
			if ( row >= 56 && row <= 60 ) {
				return multiplayer;
			}
			if ( row == 47 ) {
				return !academy && !multiplayer;
			}
			if ( row == 49 && censored ) {
				return false;
			}
			if ( ( row >= 46 && row <= 49 ) || row == 53 ) {
				return !multiplayer;
			}
			return row == 61 || ( row == 62 && !academy ) || row == 44 || row == 45 || ( row >= 50 && row <= 52 );
		}
		if ( page == 3 ) {
			return row >= 6 && row <= 10 && ( row != 8 || academy || !multiplayer );
		}
		if ( page == 1 ) {
			if ( row == 28 ) {
				return modified;
			}
			return row >= 17 && row <= 27 && ( row != 18 || !academy ) && ( row != 27 || academy );
		}
		return false;
	}
};

}
