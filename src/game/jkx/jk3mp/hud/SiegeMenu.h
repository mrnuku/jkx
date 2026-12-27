#pragma once

#include "../../hud/ListCapture.h"
#include "../../hud/MenuRect.h"
#include "../../mp/ArenaTeam.h"
#include "../../mp/PlayerSetup.h"

namespace jkx {
// siege_class.menu uses three horizontal image lists. Item_SetScreenCoords
// adds each list's one-unit border to its authored origin.
constexpr int SiegeFeedLeftJK3MP( int feed ) {
	return feed == 0 ? 327 : feed == 1 ? 480 : 321;
}

constexpr int SiegeFeedTopJK3MP( int feed ) {
	return feed == 2 ? 300 : 247;
}

constexpr int SiegeFeedHitJK3MP( int x, int y ) {
	for ( int i = 0; i < 3; ++i ) {
		if ( MenuRect( x, y, SiegeFeedLeftJK3MP( i ), SiegeFeedTopJK3MP( i ), i == 2 ? 311 : 148, 52 ) ) {
			return i;
		}
	}
	return -1;
}

struct siegeFeedJK3MP_t {
	int count  = 0;
	int first  = 0;
	int cursor = 0;
	int choice = 0;

	constexpr setupScrollMP_t Scroll( int feed ) const {
		return { false, count, feed == 2 ? 311 : 148, first, 34 };
	}

	constexpr int Hit( int feed, int x, int y ) const {
		const int index = first + x / 34;
		return x > 0 && x < Scroll( feed ).MaxPage( ) * 34 && y > 0 && y < 36 && index < count ? index : -1;
	}

	constexpr bool Navigate( int feed, int step, bool page ) {
		const setupScrollMP_t scroll = Scroll( feed );
		const int			  next	 = scroll.Navigate( cursor, step, false, page );
		if ( next < 0 ) {
			return false;
		}
		const bool select = page || ( next != cursor && next >= first );
		cursor			  = next;
		first			  = scroll.PageFirst( next );
		if ( select ) {
			choice = next;
		}
		return select;
	}
};

// CG_GetClassCount reads the team's installed class. A userinfo request
// can precede the reinforcement that actually changes the player's kit.
constexpr int SiegeRosterSlotJK3MP( bool spectator, int team, int side, int approvedSide, int slot, int count ) {
	return !spectator && team == side && approvedSide == side && slot > 0 && slot <= count && count <= 16 ? slot : 0;
}

constexpr bool CurrentSiegeChoiceJK3MP( bool spectating, int side, int slot, int selectedSide, int selectedSlot ) {
	return !spectating && slot > 0 && side == selectedSide && slot == selectedSlot;
}

// Item_TextScroll_MaxScroll leaves one line of context on the last page.
// siege_class.menu uses an 85-unit viewport and a 13-unit line height.
constexpr int siegeDescriptionRows = 85 / 13;

constexpr int SiegeScrollLimitJK3MP( int lines ) {
	return lines < siegeDescriptionRows ? 0 : lines - siegeDescriptionRows + 1;
}

constexpr int SiegeScrollPositionJK3MP( int first, int limit ) {
	return first < 0 ? 0 : first > limit ? limit : first;
}

constexpr bool SiegeScrollHitJK3MP( int x, int y ) {
	return MenuRect( x, y, 327, 356, 300, 85 );
}

constexpr int SiegeThumbJK3MP( int first, int limit ) {
	return 373 + ( limit > 0 ? 35 * first / limit : 0 );
}

// Item_TextScroll_OverLB tests the window edge, one unit beyond the painted track.
struct siegeScrollClick_t {
	int	 delta;
	bool drag;
};

constexpr siegeScrollClick_t SiegeScrollClickJK3MP( int x, int y, int thumb ) {
	if ( !SiegeScrollHitJK3MP( x, y ) || x <= 611 ) {
		return { 0, false };
	}
	if ( y < 372 || y > 425 ) {
		return { y < 372 ? -1 : 1, false };
	}
	if ( y > thumb && y < thumb + 16 ) {
		return { 0, true };
	}
	if ( y > 372 && y < thumb ) {
		return { -siegeDescriptionRows, false };
	}
	return { y > thumb + 16 ? siegeDescriptionRows : 0, false };
}

// Item_StartCapture retains the pressed arrow until release. Moving the
// pointer out of the item suppresses repeat without resetting acceleration.
struct siegeCaptureJK3MP_t {
	listCapture_t scroll;
	bool		  active = false;

	constexpr void Begin( siegeScrollClick_t hit, int y, unsigned now ) {
		active = hit.drag || hit.delta == 1 || hit.delta == -1;
		if ( active ) {
			scroll.Begin( hit.delta, y - 356, now );
		}
	}

	constexpr void Drag( int y, int limit, int &first ) {
		if ( active && !scroll.step ) {
			scroll.Drag( y - 356, 85, limit, first );
		}
	}

	constexpr void Repeat( unsigned now, int x, int y, int limit, int &first ) {
		if ( active && scroll.step && scroll.Repeat( now ) && SiegeScrollHitJK3MP( x, y ) ) {
			first = SiegeScrollPositionJK3MP( first + scroll.step, limit );
		}
	}

	// Item_TextScroll_Paint keeps a one-unit gap above the bottom arrow.
	// Hit testing continues to use the unclipped position.
	constexpr int DrawThumb( int y, int first, int limit ) const {
		const int thumb = active && y >= 381 && y <= 416 ? y - 8 : SiegeThumbJK3MP( first, limit );
		return thumb > 407 ? 407 : thumb;
	}
};

constexpr int siegeDescriptionWidth = 300 - 16 - 10;

struct siegeLine_t {
	int start;
	int end;
};

// Item_TextScroll_BuildLines measures through the current character before
// accepting a break. Keep punctuation with its word, including hanging
// punctuation in languages that allow breaks between individual characters.
template<class Measure>
constexpr siegeLine_t SiegeLineJK3MP( const char *text, int &cursor, bool unspaced, Measure measure ) {
	while ( text[ cursor ] == ' ' ) {
		++cursor;
	}
	const int start = cursor;
	int		  best	= start;
	while ( text[ cursor ] ) {
		const int before = cursor;
		if ( text[ cursor ] == '\n' || text[ cursor ] == '\r' ) {
			if ( text[ cursor++ ] == '\r' && text[ cursor ] == '\n' ) {
				++cursor;
			}
			return { start, before };
		}
		unsigned int ch		 = 0;
		const float	 width	 = measure( start, cursor, ch );
		const bool	 hanging = unspaced && ( ch == 0x3001 || ch == 0x3002 || ch == 0xff0c || ch == 0xff0e ||
											 ch == 0xff01 || ch == 0xff1f || ch == 0xff1a || ch == 0xff1b );
		if ( width >= siegeDescriptionWidth && !hanging ) {
			// A single oversized glyph must still advance, without cutting its UTF-8 bytes.
			cursor = best > start ? best : before > start ? before : cursor;
			break;
		}
		if ( ch == ' ' || ch == '!' || ch == '?' || ch == ',' || ch == '.' || ch == ';' || ch == ':' ||
			 ( unspaced && ch > 255 ) ) {
			best = cursor;
		}
	}
	return { start, cursor };
}

// siege_class.menu places these two actions beside the team icons.
// The captions are decorations. Rect_ContainsPoint excludes the border.
constexpr teamRequestMP_t SiegeTeamHitJK3MP( int x, int y ) {
	if ( MenuRect( x, y, 556, 45, 32, 32 ) ) {
		return teamRequestMP_t::SPECTATOR;
	}
	return MenuRect( x, y, 556, 85, 32, 32 ) ? teamRequestMP_t::AUTO : teamRequestMP_t::COUNT;
}

constexpr teamRequestMP_t NextSiegeActionJK3MP( int side, teamRequestMP_t focus ) {
	return focus == teamRequestMP_t::SPECTATOR			 ? teamRequestMP_t::AUTO
		   : focus == teamRequestMP_t::AUTO || side != 2 ? teamRequestMP_t::COUNT
														 : teamRequestMP_t::SPECTATOR;
}

constexpr int SiegeObjectiveHitJK3MP( int side, int x, int y ) {
	const int left = side == 1 ? 22 : 273;
	if ( !MenuRect( x, y, left, 120, 24, 240 ) ) {
		return 0;
	}
	const int offset = ( y - 120 ) % 30;
	return offset > 0 && offset < 24 ? 1 + ( y - 120 ) / 30 : 0;
}

constexpr int SiegeFooterJK3MP( int x, int y ) {
	return MenuRect( x, y, 325, 460, 150, 26 ) ? 1 : MenuRect( x, y, 480, 460, 150, 26 ) ? 2 : 0;
}

constexpr int SiegeClassHitJK3MP( int x, int y ) {
	for ( int i = 0; i < 6; ++i ) {
		if ( MenuRect( x, y, 328 + i * 51, 165, 45, 45 ) ) {
			return i;
		}
	}
	return -1;
}

constexpr int SiegeSideHitJK3MP( int x, int y ) {
	return MenuRect( x, y, 355, 66, 45, 45 ) ? 1 : MenuRect( x, y, 455, 67, 45, 45 ) ? 2 : 0;
}

constexpr int SiegeButtonClassJK3MP( int button ) {
	constexpr int order[] = { 0, 5, 4, 1, 2, 3 };
	return button >= 0 && button < 6 ? order[ button ] : -1;
}
}
