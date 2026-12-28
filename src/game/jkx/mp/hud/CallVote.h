// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// The two PC menus use different list heights but only paint complete
// rows inside the frame and its two-unit insets.
constexpr int ProposalRows = 7;

constexpr bool ProposalRowMP( int tab, int row ) {
	return row >= 0 && row < 15 && ( row < 4 || ( row < 7 ? 0 : row < 9 ? 1 : row / 3 - 1 ) == tab );
}

constexpr bool ProposalControlMP( int tab, int row ) {
	return ProposalRowMP( tab, row ) && row != 9 && row != 12;
}

// Menu_HandleMouseMove clears WINDOW_MOUSEOVER on leave. Only another
// focusable item takes WINDOW_HASFOCUS. Tab simulates entering that item.
constexpr bool ProposalEnterMP( int next, int &focus, int &hover, bool &kickExited ) {
	// Both fade scripts target message_arena, absent from both menus.
	// Kick's separate mouseExit changes the border to opaque grey.
	if ( hover == 13 && hover != next ) {
		kickExited = true;
	}
	hover = next;
	if ( next < 0 || next == focus ) {
		return false;
	}
	focus = next;
	return true;
}

constexpr int ProposalLimitMP( int count ) {
	return count > ProposalRows ? count - ProposalRows : 0;
}

// Item_ListBox_HandleKey pages by the full height (120 or 108).
// Keep the selected feeder visible even in the inset Outcast frame.
constexpr int ProposalPageMP( int height ) {
	return height / 15;
}

constexpr int ProposalHitMP( int y, int first, int count ) {
	const int row = ( y - 2 ) / 15;
	return y > 0 && row < ProposalRows && first + row < count ? first + row : -1;
}

enum class proposalKey_t {
	ARROW,
	PAGE,
	EDGE,
	WHEEL
};

constexpr void NavigateProposalMP( proposalKey_t key, int step, int height, int count, int &choice, int &first ) {
	const int last = ProposalLimitMP( count );
	// Home, End and the OpenJK wheel extension move only the window.
	// They must never silently change which player or map OK will submit.
	if ( key == proposalKey_t::EDGE ) {
		first = step < 0 ? 0 : last;
	} else if ( key == proposalKey_t::WHEEL ) {
		first += step;
		first = first < 0 ? 0 : first > last ? last : first;
	} else if ( count > 0 ) {
		choice += step * ( key == proposalKey_t::PAGE ? ProposalPageMP( height ) : 1 );
		choice = choice < 0 ? 0 : choice >= count ? count - 1 : choice;
		if ( choice < first ) {
			first = choice;
		} else if ( choice >= first + ProposalRows ) {
			first = choice - ProposalRows + 1;
		}
	}
}

constexpr int ProposalThumbMP( int top, int height, int first, int count ) {
	return top + 17 + ( count > ProposalRows ? first * ( height - 50 ) / ProposalLimitMP( count ) : 0 );
}

// Item_ListBox_ThumbDrawPosition follows the pointer between the ends.
// Paint clips the last pixel separately from the thumb's hit rectangle.
constexpr int ProposalDrawThumbMP( int top, int height, int first, int count, int y, bool dragging ) {
	const int thumb =
		dragging && y >= top + 25 && y <= top + height - 25 ? y - 8 : ProposalThumbMP( top, height, first, count );
	return thumb > top + height - 34 ? top + height - 34 : thumb;
}

constexpr int ProposalDragMP( int y, int height, int count ) {
	const int limit = ProposalLimitMP( count );
	return height <= 50 || y <= 25 ? 0 : y >= height - 25 ? limit : ( y - 25 ) * limit / ( height - 50 );
}

// Both menus use the outer sixteen units for input, one beyond the art.
constexpr int ProposalScrollStepMP( int y, int height, int thumb ) {
	if ( y > 0 && y < 16 ) {
		return -1;
	}
	if ( y > height - 16 && y < height ) {
		return 1;
	}
	if ( y > 16 && y < thumb ) {
		return -ProposalPageMP( height );
	}
	return y > thumb + 16 && y <= height - 16 ? ProposalPageMP( height ) : 0;
}
}
