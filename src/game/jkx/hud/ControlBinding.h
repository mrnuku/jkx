// Copyright (C) 2026 JKX
#pragma once

#include "../../../framework/ControlCapture.h"
#include "MenuCondition.h"

namespace jkx {
constexpr int ControlRow( const char *retail ) {
	for ( int i = 0; i < ControlSlots; ++i ) {
		if ( MenuEqual( retail, ControlRetail( i ) ) ) {
			return i;
		}
	}
	return -1;
}

constexpr int StepControl( int row, int step, int count = ControlRows ) {
	if ( count <= 0 ) {
		return -1;
	}
	if ( step == 0 ) {
		return row;
	}
	if ( row < 0 || row >= count ) {
		return step < 0 ? count - 1 : 0;
	}
	return ( row + ( step < 0 ? -1 : 1 ) + count ) % count;
}

// The two arena strips share actions, but Academy swaps Player and
// Add Bot. Siege reuses the same three cells for different actions.
constexpr int PauseRow( int column, bool academy, bool multiplayer, bool siege ) {
	if ( column < 0 || column >= ( multiplayer ? 9 : 6 ) ) {
		return -1;
	}
	if ( academy && multiplayer && column >= 1 && column <= 3 ) {
		if ( siege ) {
			return column + 8;
		}
		return column == 1 ? 1 : 5 - column;
	}
	return column;
}

// Keep the focus IDs of the original three binding groups. The other
// negative IDs belong to the description, resume, back and heading items.
constexpr int ControlGroups	  = 9;
constexpr int ControlLimit	  = 15;
constexpr int FirstControlTab = -ControlGroups - 4;

// The campaign toolbar precedes the tab groups. Resume and Back already
// have dedicated slots. The active Controls label is decorative in Outcast.
constexpr int ControlToolbarFocusSP( int button ) {
	return FirstControlTab - 1 - button;
}

constexpr int ControlToolbarButtonSP( int focus ) {
	return focus < FirstControlTab && focus >= ControlToolbarFocusSP( 4 ) ? FirstControlTab - 1 - focus : -1;
}

constexpr int ControlTab( int focus ) {
	return focus == -1 ? 0 : focus <= -6 && focus >= FirstControlTab ? -focus - 5 : -1;
}

constexpr int ControlCount( int group, bool academy, bool multiplayer ) {
	// PC itemDef order within each group. Academy folds inventory cycling
	// into interaction in MP and has no separate inventory binding page.
	switch ( group ) {
		case 0:
			return ControlRows;
		case 1:
			return academy ? ( multiplayer ? 11 : 8 ) : ( multiplayer ? 8 : 9 );
		case 2:
			return academy ? 13 : 12;
		case 3:
			return multiplayer ? 7 : academy ? 15 : 10;
		case 4:
			return multiplayer ? 10 : 0;
		case 5:
			return academy ? 0 : multiplayer ? 7 : 8;
		case 6:
			return multiplayer ? 0 : 5;
		case 7:
			return 2 + ( academy ? ( multiplayer ? 12 : 1 ) : multiplayer ? 5 : 0 );
		case 8:
			return !academy && !multiplayer ? 9 : 8;
		default:
			return 0;
	}
}

// Both ingame_controls onOpen scripts in Outcast select weapons.
// Academy opens movement before the first focus event.
constexpr int InitialControlTab( bool academy ) {
	return academy ? 0 : 2;
}

constexpr int StepControlTab( int group, int step, bool academy, bool multiplayer ) {
	if ( !step ) {
		return group;
	}
	for ( int i = 0; i < ControlGroups; ++i ) {
		group = StepControl( group, step, ControlGroups );
		if ( ControlCount( group, academy, multiplayer ) > 0 ) {
			return group;
		}
	}
	return -1;
}

constexpr bool ControlPreference( int group, int row ) {
	return row >= 0 && ( group == 8 || ( group == 7 && row < 2 ) );
}

// Scroll_Slider_ThumbFunc keeps the original thumb captured even after
// leaving its row, clamping the horizontal cursor to the track.
constexpr float ControlFraction( float value, float low, float high ) {
	return high <= low || value <= low ? 0.f : value >= high ? 1.f : ( value - low ) / ( high - low );
}

constexpr float ControlTrack( bool multiplayer ) {
	return multiplayer ? 96.f : 128.f;
}

// Item_StartCapture runs before Item_Slider_HandleKey. The last six
// units of a thumb at maximum extend past the track but still drag.
constexpr bool ControlSliderHit( float x, float y, float fraction, bool multiplayer, bool press, bool &dragging ) {
	const float width = ControlTrack( multiplayer );
	const float thumb = fraction * width;
	if ( press && x > thumb - 6 && x < thumb + 6 && y > -2 && y < ( multiplayer ? 18 : 14 ) ) {
		dragging = true;
	}
	return dragging || ( x > -6 && x < width );
}

constexpr bool ControlPitch( float pitch, int mask ) {
	return ( pitch < 0.f ) != ( ( mask & 1 ) != 0 );
}

constexpr float ControlPitchValue( bool inverted, int mask ) {
	return inverted != ( ( mask & 1 ) != 0 ) ? -0.022f : 0.022f;
}

// Item_Multi_FindCvarByValue falls back to index zero before stepping.
// Keep the display lookup separate so custom resolutions remain visible.
constexpr int StepMulti( int current, int step, int count ) {
	return StepControl( current < 0 ? 0 : current, step, count );
}

constexpr int MultiPointerStep( bool academy, bool right, bool wheelUp, bool wheelDown ) {
	// OpenJK added wheel selection to the Academy PC multi handlers.
	if ( !academy && ( wheelUp || wheelDown ) ) {
		return 0;
	}
	return academy && ( right || wheelDown ) ? -1 : 1;
}

constexpr int ControlChoice( int current, bool academy, bool reverse ) {
	// The original Outcast multi handler advances on either mouse button.
	return StepMulti( current, MultiPointerStep( academy, reverse, false, false ), 3 );
}

// Campaign Item_Bind_HandleKey greys the other items while waiting.
// The arena handler still owns the next key but leaves their colors alone.
constexpr bool ControlInactive( bool multiplayer, bool capturing, bool selected ) {
	return !multiplayer && capturing && !selected;
}

// Both campaign controls pages center a blank caption together with
// UI_KEYBINDSTATUS. Item_OwnerDraw_Paint adds eight pixels after the caption.
constexpr int BindStatusOffsetSP( int captionWidth, int statusWidth ) {
	return captionWidth + 8 - ( captionWidth + statusWidth ) / 2;
}

// Outcast BindingFromName capitalizes key labels, never the translated
// separator. Leave UTF-8 bytes intact as in Academy's localized menus.
constexpr char ControlKeyLetter( char c, bool academy ) {
	return !academy && c >= 'a' && c <= 'z' ? char( c - 'a' + 'A' ) : c;
}
} // namespace jkx
