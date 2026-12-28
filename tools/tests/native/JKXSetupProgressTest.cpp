// Copyright (C) 2026 JKX
// SPDX-License-Identifier: GPL-3.0-or-later
// Exercise the real setup window, software renderer and SDL event filter. Only
// the engine services normally supplied by precompiled.h are stand-ins.
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

struct idStr : std::string {
	using std::string::string;
	using std::string::operator=;

	idStr( const std::string &text ) : std::string( text ) {
	}

	int Length( ) const {
		return int( size( ) );
	}

	bool IsEmpty( ) const {
		return empty( );
	}

	void Clear( ) {
		clear( );
	}

	idStr Left( int n ) const {
		return substr( 0, n );
	}

	idStr Right( int n ) const {
		return substr( Length( ) > n ? Length( ) - n : 0 );
	}

	static int Cmp( const char *a, const char *b ) {
		return SDL_strcmp( a, b );
	}

	int Cmp( const char *b ) const {
		return Cmp( c_str( ), b );
	}

	int Icmp( const char *b ) const {
		return SDL_strcasecmp( c_str( ), b );
	}
};

struct idStrList : std::vector<idStr> {
	int Num( ) const {
		return int( size( ) );
	}
};

static const char *va( const char *format, ... ) {
	static char text[ 512 ];
	va_list		args;
	va_start( args, format );
	SDL_vsnprintf( text, sizeof( text ), format, args );
	va_end( args );
	return text;
}

void Sys_SDL_ApplyVideoHintDefaults( ) {
}

static void Sys_Printf( const char *, ... ) {
}

struct TestCvars {
	bool GetCVarBool( const char * ) const {
		return false;
	}
};

static TestCvars  cvars;
static TestCvars *cvarSystem = &cvars;

static void Check( bool ok, const char *what ) {
	if ( !ok ) {
		std::fprintf( stderr, "JKX installation progress failed (%s): %s\n", what, SDL_GetError( ) );
		std::exit( 1 );
	}
}

static SDL_Window *window;

static SDL_Window *HiddenTestWindow( const char *title, int w, int h, SDL_WindowFlags flags ) {
	// Bundled SDL has no dummy video driver. Confirm production requests a
	// visible window, then keep it hidden throughout this unattended test.
	Check( !( flags & SDL_WINDOW_HIDDEN ), "visible setup window requested" );
	window = SDL_CreateWindow( title, w, h, flags | SDL_WINDOW_HIDDEN );
	return window;
}

#define __PRECOMPILED_H__
#define SDL_CreateWindow HiddenTestWindow
#include "../../../src/tools/setup/SetupUI.cpp"
#undef SDL_CreateWindow

static bool ColorAt( SDL_Surface *frame, int x, int y, unsigned color ) {
	Uint8 r, g, b, a;
	Check( SDL_ReadSurfacePixel( frame, x * frame->w / 624, y * frame->h / 184, &r, &g, &b, &a ), "read pixel" );
	return ( unsigned( r ) << 16 | unsigned( g ) << 8 | b ) == color;
}

static void Click( SDL_Renderer *renderer, float x, float y ) {
	SDL_Event event		  = { };
	event.type			  = SDL_EVENT_MOUSE_BUTTON_DOWN;
	event.button.windowID = SDL_GetWindowID( window );
	event.button.button	  = SDL_BUTTON_LEFT;
	event.button.down	  = true;
	Check( SDL_RenderCoordinatesToWindow( renderer, x, y, &event.button.x, &event.button.y ), "button transform" );
	Check( SDL_PushEvent( &event ), "queue mouse event" );
}

static void TestInstall( const char *title, const char *name ) {
	window = nullptr;
	Check( jkxSetup::BeginInstallProgress( title ) && window, "begin installation" );
	const SDL_WindowID id		= SDL_GetWindowID( window );
	SDL_Renderer	  *renderer = SDL_GetRenderer( window );
	Check( id && renderer && ( SDL_GetWindowFlags( window ) & SDL_WINDOW_HIDDEN ), "hidden native window" );
	Check( jkxSetup::progress.subject == name, "game subtitle" );
	Check( jkxSetup::Progress( 1, 2, "maps/example.map   16384 B" ), "halfway update" );
	SDL_Surface *frame = SDL_RenderReadPixels( renderer, nullptr );
	Check( frame != nullptr, "software frame" );
	Check( ColorAt( frame, 100, 95, 0x155f76 ) && ColorAt( frame, 500, 95, 0x183048 ), "halfway fill" );
	Check( ColorAt( frame, 485, 150, 0x183048 ), "cancel button drawn" );
	SDL_DestroySurface( frame );
	Click( renderer, 430, 150 );
	Check( jkxSetup::Progress( 1, 2 ), "outside click ignored" );
	Click( renderer, 536, 150 );
	Check( !jkxSetup::Progress( 1, 2 ), "cancel click" );
	Check( !jkxSetup::Progress( 2, 2 ), "cancel remains latched" );
	jkxSetup::EndProgress( );
	Check( !SDL_GetWindowFromID( id ), "close installation window" );
}

int main( int, char ** ) {
	SDL_SetMainReady( );
	Check( SDL_Init( SDL_INIT_VIDEO ), "initialize SDL" );
	TestInstall( "jk2", "Jedi Outcast" );
	TestInstall( "jk3", "Jedi Academy" );
	SDL_Quit( );
	return 0;
}
