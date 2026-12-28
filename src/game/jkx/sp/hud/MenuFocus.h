// Copyright (C) 2026 JKX
#pragma once
#include "../../hud/MenuRect.h"

namespace jkx {
// datapad*.menu declares the current page as decoration. The other
// controls are Resume, previous/next, and Academy's Moves multi and list.
enum padControl_t {
	PAD_NONE   = -1,
	PAD_RESUME = 4,
	PAD_PREV,
	PAD_NEXT,
	PAD_CATEGORY,
	PAD_LIST
};

// Menu_SetNextCursorItem follows itemDef order, including controls
// whose order differs from the horizontal row of tab labels.
constexpr int DatapadFocusSP( const int *items, int count, int current, int direction ) {
	if ( count <= 0 ) {
		return PAD_NONE;
	}
	for ( int i = 0; i < count; ++i ) {
		if ( items[ i ] == current ) {
			return items[ ( i + direction + count ) % count ];
		}
	}
	return items[ direction > 0 ? 0 : count - 1 ];
}

constexpr bool DatapadClickSP( int focus, int hover ) {
	return focus != PAD_NONE && focus == hover;
}

// Item_ListBox_MouseEnter reserves the scrollbar even on short lists.
// The two-pixel inset is applied before truncating to the feeder row.
constexpr int movesScrollWidth = 16;

constexpr int MovesRowJK3SP( float x, float y, float width, float height, int rowHeight, int count ) {
	if ( rowHeight <= 0 || !MenuRect( x, y, 0, 0, width - movesScrollWidth, height ) ) {
		return -1;
	}
	const int row = int( ( y - 2 ) / rowHeight );
	return row >= 0 && row < count ? row : -1;
}

constexpr int DatapadControlSP( bool academy, int page, int x, int y ) {
	for ( int i = 0; i < 5; ++i ) {
		const int row = academy && i >= 2 && i <= 3 ? 5 - i : i;
		if ( page == row ) {
			continue;
		}
		const int left = academy ? 20 + i * 120 : i <= 1 ? 130 : i == 2 ? 274 : 417;
		const int top  = !academy && ( i == 0 || i == PAD_RESUME ) ? 382 : 420;
		if ( MenuRect( x, y, left, top, academy ? 120 : 95, 25 ) ) {
			return row;
		}
	}
	if ( !page ) {
		return PAD_NONE;
	}
	if ( academy && page == 2 ) {
		if ( MenuRect( x, y, 25, 77, 340, 14 ) ) {
			return PAD_CATEGORY;
		}
		return MenuRect( x, y, 25, 130, 253, 250 ) ? PAD_LIST : PAD_NONE;
	}
	const int top = academy ? 382 : 384;
	if ( MenuRect( x, y, academy ? 245 : 265, top, 32, 26 ) ) {
		return PAD_PREV;
	}
	return MenuRect( x, y, academy ? 364 : 344, top, 32, 26 ) ? PAD_NEXT : PAD_NONE;
}

constexpr bool DatapadActionSP( int control, int &page, int &delta ) {
	if ( control >= 0 && control < PAD_RESUME ) {
		page = control;
	} else if ( control == PAD_PREV || control == PAD_NEXT ) {
		delta = control == PAD_NEXT ? 1 : -1;
	}
	return control == PAD_RESUME;
}

// Item_ListBox_HandleKey shares the deadline across rows, with a strict cutoff.
constexpr bool MovesDoubleClickJK3SP( int now, int previous ) {
	return previous >= 0 && now >= previous && now - previous < 300;
}

// Match the visible controls in DrawCampaignSabers. The gap between
// swatches must never change a colour or activate the last focused row.
constexpr int SaberFocusJK3( int x, int y, int upgrade, int type, bool creation = false ) {
	if ( creation && MenuRect( x, y, 59, 444, 130, 24 ) ) {
		return 7;
	}
	for ( int i = 0; upgrade == 2 && i < 3; ++i ) {
		if ( MenuRect( x, y, 32, 132 + i * 20, 160, 16 ) ) {
			return 0;
		}
	}
	for ( int i = 0; i < ( type == 1 ? 2 : 1 ); ++i ) {
		if ( MenuRect( x, y, 240, 132 + i * 20, 160, 16 ) ) {
			return 1 + i;
		}
		for ( int color = 0; color < 5; ++color ) {
			if ( MenuRect( x, y, 446 + color * 34, i ? 170 : 124, 24, 24 ) ) {
				return 3 + i;
			}
		}
	}
	return MenuRect( x, y, 455, 444, 130, 24 ) ? 6 : -1;
}

constexpr int SaberButtonJK3( int row, int x, int y ) {
	return row == 0 ? ( y - 132 ) / 20 : row == 3 || row == 4 ? ( x - 446 ) / 34 : 0;
}

// Hilt labels are multi controls. Type and colour buttons are separate
// focus stops, and changing their focus does not change the preview.
constexpr int SaberOptionsJK3( int row, int upgrade, int type ) {
	switch ( row ) {
		case 0:
			return upgrade == 2 ? 3 : 0;
		case 2:
			return type == 1 ? 1 : 0;
		case 3:
			return 5;
		case 4:
			return type == 1 ? 5 : 0;
		case 5:
			// saber.menu comments out fightingstylebutton1 through 3.
			// Only saberstyle.menu has an active style selector.
			return 0;
		default:
			return 1;
	}
}

// ui/saber.menu declares Back before the final button, only during creation.
constexpr int SaberNextRowJK3( int row, int upgrade, int type, bool previous, bool creation ) {
	do {
		if ( creation && row == 7 ) {
			row = previous ? 5 : 6;
		} else if ( creation && row == ( previous ? 6 : 5 ) ) {
			row = 7;
		} else {
			row = ( row + ( previous ? 6 : 1 ) ) % 7;
		}
	} while ( !SaberOptionsJK3( row, upgrade, type ) );
	return row;
}

constexpr int SaberTabJK3( int &row, int option, int upgrade, int type, bool previous, bool creation = false ) {
	const int direction = previous ? -1 : 1;
	const int next		= option + direction;
	if ( next >= 0 && next < SaberOptionsJK3( row, upgrade, type ) ) {
		return next;
	}
	row = SaberNextRowJK3( row, upgrade, type, previous, creation );
	return direction > 0 ? 0 : SaberOptionsJK3( row, upgrade, type ) - 1;
}

constexpr bool SaberWheelJK3( int row ) {
	return row == 1 || row == 2 || row == 5;
}

// Item_SetFocus skips hidden and disabled buttons in either direction.
constexpr int CampaignFocus( int cursor, int direction, int count, unsigned int enabled ) {
	for ( int i = 0; i < count; ++i ) {
		cursor = ( cursor + direction + count ) % count;
		if ( enabled & ( 1u << cursor ) ) {
			return cursor;
		}
	}
	return -1;
}

// Keyboard focus reaches the Help action after the explicit Back
// control. Movement commands keep their existing direct row navigation.
constexpr int CampaignMenuFocus( int cursor, int direction, int count, unsigned int enabled, bool help ) {
	if ( help ) {
		enabled |= 1u << count;
		++count;
	} else if ( cursor == count && direction > 0 ) {
		// Moving down off the Help stop wraps to the first enabled row.
		cursor = -1;
	}
	return CampaignFocus( cursor, direction, count, enabled );
}

constexpr int DatapadTab( bool academy, int page, int step ) {
	// Academy puts Force before Moves. Outcast uses Inventory before Force.
	const int order[] = { 0, 1, 3, 2 };
	return academy ? order[ ( order[ page ] + step + 4 ) % 4 ] : ( page + step + 4 ) % 4;
}

constexpr bool PowerFocusJK3( int row, int pending, int level ) {
	return row == 9 || ( row == 8 ? pending >= 0 : pending < 0 ? level < 3 : row == pending );
}

// ingamemissionselect1..3 use the same fadeCycle, fadeAmount and
// transition2 intervals. Sample elapsed game time so saves retain the phase.
constexpr float MissionStepJK3( int elapsed, int interval, int steps ) {
	return elapsed <= 0 ? 0 : elapsed >= interval * steps ? 1 : float( elapsed / interval ) / steps;
}
}
