#include "../../../src/game/jkx/mp/hud/CallVote.h"

namespace {
constexpr bool CheckProposalNavigation( int height, int page ) {
	using namespace jkx;
	int choice = 0;
	int first  = 0;
	NavigateProposalMP( proposalKey_t::PAGE, 1, height, 12, choice, first );
	if ( choice != page || first != page - 6 ) {
		return false;
	}
	NavigateProposalMP( proposalKey_t::EDGE, 1, height, 12, choice, first );
	if ( first != 5 || choice != page ) {
		return false;
	}
	NavigateProposalMP( proposalKey_t::WHEEL, -1, height, 12, choice, first );
	if ( first != 4 || choice != page ) {
		return false;
	}
	NavigateProposalMP( proposalKey_t::PAGE, 1, height, 12, choice, first );
	NavigateProposalMP( proposalKey_t::ARROW, 1, height, 12, choice, first );
	if ( choice != 11 || first != 5 ) {
		return false;
	}
	NavigateProposalMP( proposalKey_t::EDGE, -1, height, 12, choice, first );
	if ( choice != 11 || first != 0 ) {
		return false;
	}
	NavigateProposalMP( proposalKey_t::PAGE, -1, height, 12, choice, first );
	NavigateProposalMP( proposalKey_t::PAGE, -1, height, 12, choice, first );
	NavigateProposalMP( proposalKey_t::ARROW, -1, height, 12, choice, first );
	NavigateProposalMP( proposalKey_t::PAGE, 1, height, 0, choice, first );
	return choice == 0 && first == 0;
}

static_assert( CheckProposalNavigation( 120, 8 ) && CheckProposalNavigation( 108, 7 ) );
static_assert( jkx::ProposalHitMP( 16, 2, 4 ) == 2 && jkx::ProposalHitMP( 17, 2, 4 ) == 3 );
static_assert( jkx::ProposalHitMP( 32, 2, 4 ) == -1 && jkx::ProposalHitMP( 107, 0, 9 ) == -1 );
}
