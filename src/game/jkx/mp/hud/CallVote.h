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

constexpr int ProposalThumbMP( int top, int height, int first, int count ) {
	return top + 17 + ( count > ProposalRows ? first * ( height - 50 ) / ProposalLimitMP( count ) : 0 );
}
}
