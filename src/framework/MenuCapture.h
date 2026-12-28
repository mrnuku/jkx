// Copyright (C) 2026 JKX
#pragma once

namespace openq4 {
enum menuCapture_t {
	MENU_CAPTURE_NONE  = 0,
	MENU_CAPTURE_FORCE = 1 << 2,
	MENU_CAPTURE_VOICE = 1 << 3
};

constexpr int menuCaptureMask = MENU_CAPTURE_FORCE | MENU_CAPTURE_VOICE;

// Only a new press belongs to the editor. Gameplay must receive the
// matching release for a binding already held when the editor opened.
constexpr bool MenuOwnsPress( int inhibit, bool held, bool down ) {
	return ( inhibit & menuCaptureMask ) && !held && down;
}

constexpr bool EndPointerCapture( menuCapture_t owner, bool held, bool covered, bool newClick ) {
	return owner != MENU_CAPTURE_NONE && ( !held || covered || newClick );
}
}
