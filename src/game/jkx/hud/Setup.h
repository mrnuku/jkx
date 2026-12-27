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

struct setupPage_t {
	int			 page;
	int			 focus;
	videoDraft_t original;
	videoDraft_t video;

	constexpr bool Visible( int row, bool academy, bool multiplayer ) const {
		if ( row < 0 || !page ) {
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
		if ( page == 3 ) {
			return row >= 6 && row <= 10 && ( row != 8 || academy || !multiplayer );
		}
		if ( page == 1 ) {
			if ( row == 28 ) {
				return video.Changed( original );
			}
			return row >= 17 && row <= 27 && ( row != 18 || !academy ) && ( row != 27 || academy );
		}
		return false;
	}
};

constexpr int SoundTrackLeft( bool academy, bool multiplayer ) {
	return multiplayer ? 394 : academy ? 442 : 433;
}

constexpr int SoundTrackWidth( bool multiplayer ) {
	return multiplayer ? 96 : 128;
}
}
