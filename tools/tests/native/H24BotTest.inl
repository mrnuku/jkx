#include "src/game/jkx/mp/hud/BotMenu.h"

constexpr bool CheckBotPickerMP( ) {
	using menu = jkx::botMenu_t;
	menu draft;
	if ( menu::Hit( 225, 74, true ) != -1 || menu::Hit( 125, 135, false ) != -1 ) {
		return false;
	}
	if ( menu::Hit( 104, 60, true ) != -2 || menu::Hit( 106, 60, true ) != -1 || menu::Hit( 108, 45, false ) != 0 ||
		 menu::Hit( 225, 75, false ) != -1 || menu::Hit( 225, 75, true ) != 1 || menu::Hit( 225, 105, false ) != 2 ||
		 menu::Hit( 126, 135, false ) != 3 || menu::Hit( 325, 134, true ) != -1 ) {
		return false;
	}
	if ( menu::Focus( 0, 1, false ) != 2 || menu::Focus( 0, 1, true ) != 1 || menu::Focus( 0, -1, false ) != 3 ||
		 menu::Focus( 2, -1, false ) != 0 ) {
		return false;
	}
	draft.Cycle( 0, -1, 12, false );
	draft.Cycle( 2, -1, 12, false );
	draft.Cycle( 1, 1, 12, false );
	if ( draft.name != 11 || draft.skill + 1 != 5 || draft.blue ) {
		return false;
	}
	draft.Cycle( 0, 1, 12, true );
	draft.Cycle( 2, 1, 12, true );
	draft.Cycle( 1, -1, 12, true );
	return !draft.name && draft.skill + 1 == 1 && draft.blue;
}

static_assert( CheckBotPickerMP( ) );
