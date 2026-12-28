// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/hud/BotMenu.h"

constexpr bool CheckBotPickerMP( ) {
	using menu = jkx::botMenu_t;
	static_assert( menu::RowTop( 0 ) == 45 && menu::RowTop( 2 ) == 105 && menu::RowTop( 3 ) == 135 );
	static_assert( menu::LabelEnd( false ) == 168 && menu::ValueLeft( false, true ) == 176 );
	static_assert( menu::LabelEnd( true ) == 188 && menu::ValueLeft( true, true ) == 196 );
	static_assert( menu::ValueLeft( false, false ) == 168 && menu::ValueLeft( true, false ) == 188 );
	menu draft;
	if ( menu::Hit( 225, 75, true ) != -1 || menu::Hit( 126, 136, false ) != -1 ) {
		return false;
	}
	if ( menu::Hit( 105, 60, true ) != -2 || menu::Hit( 108, 50, true ) != -1 || menu::Hit( 109, 50, false ) != 0 ||
		 menu::Hit( 225, 76, false ) != -1 || menu::Hit( 225, 76, true ) != 1 || menu::Hit( 225, 106, false ) != 2 ||
		 menu::Hit( 127, 136, false ) != 3 || menu::Hit( 326, 135, true ) != -1 ) {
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
