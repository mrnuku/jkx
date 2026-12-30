// Copyright (C) 2026 JKX
// Standalone source-bound fixture assembled by jkx_ui_input.py.
#include "src/ui/retained/Runtime.h"
#include "src/ui/retained/Input.h"
#include <SDL3/SDL_gamepad.h>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <set>
#include <stdexcept>

using namespace openq4::ui;

namespace {
#include "host.inl"
#include "keys.inl"
static bool	  focused;
static double now;

static bool Sys_SDL_IsGameWindowFocused( ) {
	return focused;
}

static bool Sys_SDL_VirtualMenuPadActive( ) {
	return false;
}

static bool VR_HasInputFocus( ) {
	return false;
}

static double RetainedUI_PresentationTime( ) {
	return now;
}

struct Console {
	bool Active( ) const {
		return false;
	}
} closed, *console = &closed;

struct idStr {
	static int Icmp( const char *a, const char *b ) {
		return std::strcmp( a, b );
	}
};

struct idKeyInput {
	static int MenuControllerKey( int key );
	static bool MenuConfirmSwapped( );

	static bool IsDown( int ) {
		return false;
	}
};

#include "controller.inl"

bool idKeyInput::MenuConfirmSwapped( ) {
	return Key_MenuConfirmSwapped( 0, 0, "xbox" );
}

struct Adapter {
	Runtime		 &runtime;
	Input		  input;
	std::set<int> held;
	bool		  active = true, interactive = true, servesConsole = false, suspended = false;

	Runtime *RuntimeView( ) {
		return &runtime;
	}

	void Quarantine( bool forget ) {
		input.Cancel( forget );
		ApplyInput( );
	}

#include "gate.inl"

	void Edge( int key, bool down ) {
		if ( !AcceptInput( ) )
			return;
		auto *impl = this;

		struct {
			bool shift = false;
		} metadata;

		const bool hasMetadata = false;
		const bool repeated	   = down && held.contains( key );
		if ( down )
			held.insert( key );
		else
			held.erase( key );
		MenuInput action;
		bool	  mapped = true;
#include "mapping.inl"
		if ( !mapped )
			throw std::runtime_error( "Unmapped menu key" );
		input.Menu( key, action, down, repeated, now );
		input.Advance( now );
		ApplyInput( );
	}
};

void Check( bool ok, const std::string &context ) {
	if ( !ok )
		throw std::runtime_error( context );
}
}

int main( ) try {
	std::ifstream			file( "jedi.rui", std::ios::binary );
	const std::string		source{ std::istreambuf_iterator<char>( file ), { } };
	ScreenHost				host;
	Runtime					runtime( host );
	std::vector<Diagnostic> diagnostics;
	Check( runtime.LoadDocument( source, "guis/menu/jedi.rui", diagnostics ), "Load Jedi home" );
	Viewport viewport;
	viewport.width	= 1280;
	viewport.height = viewport.canvasHeight = 720;
	Adapter adapter{ runtime };
	auto	frame = [ & ]( ) {
		runtime.Frame( viewport, now += .02 );
	};
	auto press = [ & ]( int key ) {
		adapter.Edge( key, true );
		frame( );
		adapter.Edge( key, false );
		frame( );
	};
	std::string error;
	for ( const std::string variant : { "jk2sp", "jk2mp", "jk3sp", "jk3mp" } ) {
		Check(
			runtime.SetState(
				{ { "jedi.variant", variant }, { "jedi.active", true }, { "jedi.title", true }, { "jedi.mode", true } },
				error, now ),
			"Set home " + variant );
		frame( );
		const auto title = variant + "-front-title";
		const auto mode	 = variant + "-front-mode";
		for ( bool pad : { false, true } ) {
			const int right	 = pad ? SDL3_MapGamepadButton( SDL_GAMEPAD_BUTTON_DPAD_RIGHT ) : K_RIGHTARROW;
			const int accept = pad ? SDL3_MapGamepadButton( SDL_GAMEPAD_BUTTON_SOUTH ) : K_ENTER;
			Check( runtime.FocusControl( title, now ), "Focus " + title );
			frame( );
			focused = false;
			press( right );
			press( accept );
			Check( runtime.FocusedControl( ) == title && runtime.TakeActions( ).empty( ), "Focus gate " + title );
			focused = true;
			press( right );
			// Academy centres Exit beneath the two switches. The spatial
			// navigator chooses that nearer control before the Mode switch.
			if ( variant.starts_with( "jk3" ) ) {
				Check( runtime.FocusedControl( ) == variant + "-front-exit", "Navigate " + title );
				press( right );
			}
			Check( runtime.FocusedControl( ) == mode,
				   "Navigate " + title + " to " + mode + " reached " + runtime.FocusedControl( ) );
			press( accept );
			auto actions = runtime.TakeActions( );
			Check( actions.size( ) == 1 && actions.front( ).event == "mode", "Dispatch " + mode );
			Runtime::EventEffects effects;
			Check( runtime.RunEvent( actions.front( ).event, now, effects, error ), "Mode event " + error );
			Check( effects.actions.size( ) == 1 &&
					   std::get<std::string>( runtime.GetState( ).at( "jedi.route" ) ) == "mode",
				   "Missing home route" );
			Check( runtime.SetState( { { "jedi.route", std::string( ) } }, error, now ), "Reset route" );
			frame( );
		}
		std::printf( "%s: keyboard and SDL pad focus gate, right, accept and route passed\n", variant.c_str( ) );
	}
	return 0;
} catch ( const std::exception &e ) {
	std::fprintf( stderr, "%s\n", e.what( ) );
	return 1;
}
