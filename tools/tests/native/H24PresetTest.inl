// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ForceMenu.h"

constexpr bool ForcePagingXL( ) {
	jkx::forceMenu_t draft;
	draft.presetCount = 14;
	draft.preset	  = draft.PagePreset( 1 );
	draft.RevealPreset( 0 );
	if ( draft.preset != 6 || draft.PresetStart( ) != 1 ) {
		return false;
	}
	draft.preset = 13;
	draft.preset = draft.PagePreset( 1 );
	draft.RevealPreset( 2 );
	if ( draft.preset != 14 || draft.PresetStart( ) != 9 ) {
		return false;
	}
	draft.preset = draft.PagePreset( -1 );
	draft.RevealPreset( 9 );
	return draft.preset == 8 && draft.PresetStart( ) == 8;
}

static_assert( ForcePagingXL( ) );

constexpr bool CheckArenaPresets( bool academy ) {
	using menu = jkx::forceMenu_t;
	using fp   = jkx::forceLoadout_t;
	menu draft;
	draft.academy	  = academy;
	draft.presetCount = 2;
	draft.rank		  = 1;
	draft.selected	  = menu::Side;
	draft.Move( 1 );
	if ( draft.selected != menu::Preset || draft.NextPreset( -1 ) != 2 ) {
		return false;
	}
	draft.mouseX = 210;
	draft.mouseY = academy ? 300 : 320;
	if ( draft.Hit( 1 ) != menu::Filename ) {
		return false;
	}
	draft.mouseY += 30;
	if ( draft.Hit( 1 ) != menu::SaveTemplate ) {
		return false;
	}
	draft.mouseY = 188;
	if ( draft.PresetAtPointer( ) != 1 ) {
		return false;
	}
	draft.mouseY = 273;
	if ( draft.PresetAtPointer( ) != -1 ) {
		return false;
	}
	draft.mouseX = 300;
	if ( !draft.PresetBar( 1 ) ) {
		return false;
	}
	draft.mouseX = 210;
	draft.mouseY = 213;
	if ( draft.Hit( 1 ) != menu::Preset || draft.PresetAtPointer( ) != 2 ) {
		return false;
	}
	draft.powers = jkx::LegalizedForcePowers( "1-1-110000000000000000", 1, false, 0, false, 0, academy );
	draft.SelectPreset( 1, "7-2-033330002000011333" );
	if ( draft.powers.side != 2 || draft.Remaining( ) < 0 || draft.NextPreset( 1 ) != 2 ) {
		return false;
	}
	draft.SelectPreset( 2, "7-2-010000100000000000" );
	if ( draft.powers.level[ fp::Grip ] != 1 || draft.NextPreset( 1 ) ) {
		return false;
	}
	draft.SelectPreset( 0, nullptr );
	if ( draft.powers.side != 1 || draft.powers.level[ fp::Heal ] != 1 || draft.powers.level[ fp::Grip ] ) {
		return false;
	}
	draft.powers.level[ fp::Push ] = 1;
	draft.SelectPreset( 1, "7-1-010000000000000000" );
	draft.selected = menu::Side;
	draft.Adjust( 1 );
	if ( draft.preset || draft.powers.side != 2 || !draft.powers.level[ fp::Push ] || draft.powers.level[ fp::Heal ] ) {
		return false;
	}
	draft.teamForce = 1;
	draft.SelectPreset( 1, "7-2-010000100000000000" );
	if ( draft.powers.side != 1 || draft.powers.level[ fp::Grip ] ) {
		return false;
	}
	draft.selected = fp::Push;
	draft.Adjust( 1 );
	char request[ 23 ] = { };
	draft.Request( request );
	return draft.preset == 0 && request[ 0 ] == '1' && request[ 2 ] == '1' && request[ 7 ] == '1';
}

static_assert( CheckArenaPresets( false ) && CheckArenaPresets( true ) );
