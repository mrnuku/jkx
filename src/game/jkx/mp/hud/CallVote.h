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
}
