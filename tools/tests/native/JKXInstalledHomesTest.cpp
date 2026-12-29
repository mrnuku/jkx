// Copyright (C) 2026 JKX
// Standalone client fixture. Exercise the real setup and VFS gates together.
#include <cstdio>
#include <cstring>
#include <initializer_list>

#define JKX_SETUP
#define USE_SDL3

struct idStr {
	bool empty;

	bool IsEmpty( ) const {
		return empty;
	}

	static int Icmp( const char *a, const char *b ) {
		return std::strcmp( a, b );
	}
};

namespace jkxSetup {
struct Settings {
	idStr outcast, academy;
};

static const Settings *current;

static const Settings *Active( ) {
	return current;
}
}

static struct Cvars {
	const char *game = "jkx";
	const char *home = "";

	const char *GetCVarString( const char *key ) const {
		return !std::strcmp( key, "fs_game" ) ? game : home;
	}

	void SetCVarString( const char *key, const char *value ) {
		if ( !std::strcmp( key, "ui_jediHome" ) ) {
			home = value;
		}
	}
} vars, *cvarSystem = &vars;

static struct Mounted {
	int mask;

	int ReadFile( const char *key, void ** ) const {
		static const char *const paths[] = { "def/jk2/controls.def", "def/jk2mp_hud_text.def", "def/jk3/controls.def",
											 "def/jk3mp_hud_text.def" };
		for ( int i = 0; i < 4; ++i ) {
			if ( !std::strcmp( key, paths[ i ] ) ) {
				return mask & ( 1 << i ) ? 1 : 0;
			}
		}
		return -1;
	}
} mounted, *fileSystem = &mounted;

#include "../../../src/framework/jkx/Home.h"
#include "../../../src/framework/jkx/Home.inl"

int main( ) {
	const char *const names[] = { "jk2sp", "jk2mp", "jk3sp", "jk3mp" };
	// A stale bank on disk cannot re-enable an unchecked title. Without
	// setup (loose developer installation), only the banks decide.
	for ( int selected = -1; selected < 4; ++selected ) {
		const jkxSetup::Settings settings = { { !( selected & 1 ) }, { !( selected & 2 ) } };
		jkxSetup::current				  = selected < 0 ? nullptr : &settings;
		for ( mounted.mask = 0; mounted.mask < 16; ++mounted.mask ) {
			for ( const char *game : { "jkx", "baseoq4" } ) {
				vars.game		 = game;
				const auto homes = jkx::InstalledHomes( );
				for ( int i = 0; i < 4; ++i ) {
					const bool expected	 = !std::strcmp( game, "jkx" ) && ( selected & ( 1 << ( i / 2 ) ) ) &&
										   ( mounted.mask & ( 1 << i ) );
					vars.home			 = "";
					const auto candidate = jkx::ParseHome( names[ i ] );
					jkx::RememberHome( candidate );
					if ( homes.Supports( candidate ) != expected ||
						 std::strcmp( jkx::HomeName( jkx::PreferredHome( ) ), expected ? names[ i ] : "" ) ) {
						std::fprintf( stderr, "%s setup=%d banks=%d choice=%s\n", game, selected, mounted.mask,
									  names[ i ] );
						return 1;
					}
				}
			}
		}
	}
	std::puts( "Passed 640 home availability and preference cases" );
}
