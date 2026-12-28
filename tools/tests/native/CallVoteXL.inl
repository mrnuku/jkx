// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/hud/CallVote.h"

constexpr bool CheckProposalFocus( ) {
	int	 focus	= -1;
	int	 hover	= -1;
	bool exited = false;
	if ( !jkx::ProposalEnterMP( 13, focus, hover, exited ) || focus != 13 || hover != 13 || exited ) {
		return false;
	}
	if ( jkx::ProposalEnterMP( -1, focus, hover, exited ) || focus != 13 || hover != -1 || !exited ) {
		return false;
	}
	// Re-entry restores the border without replaying the focus sound.
	return !jkx::ProposalEnterMP( 13, focus, hover, exited ) && hover == 13 &&
		   jkx::ProposalEnterMP( 14, focus, hover, exited ) && focus == 14 && hover == 14;
}

static_assert( CheckProposalFocus( ) );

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
static_assert( jkx::ProposalScrollStepMP( 15, 120, 45 ) == -1 );
static_assert( jkx::ProposalScrollStepMP( 16, 120, 45 ) == 0 );
static_assert( jkx::ProposalScrollStepMP( 17, 120, 45 ) == -8 );
static_assert( jkx::ProposalScrollStepMP( 61, 108, 45 ) == 0 );
static_assert( jkx::ProposalScrollStepMP( 62, 108, 45 ) == 7 );
static_assert( jkx::ProposalScrollStepMP( 93, 108, 45 ) == 1 );
static_assert( jkx::ProposalDragMP( 34, 108, 12 ) == 0 && jkx::ProposalDragMP( 37, 108, 12 ) == 1 );
static_assert( jkx::ProposalDragMP( 120, 108, 12 ) == 5 && jkx::ProposalDragMP( -1, 120, 12 ) == 0 );
static_assert( jkx::ProposalDrawThumbMP( 97, 108, 5, 12, 0, false ) == 171 );
static_assert( jkx::ProposalDrawThumbMP( 97, 108, 1, 12, 137, true ) == 129 );
static_assert( jkx::ProposalDrawThumbMP( 97, 108, 1, 12, 108, true ) == 125 );
}
