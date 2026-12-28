// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ForceMenu.h"

// The initial offer is distinct from correcting an invalid build.
static_assert( jkx::PromptForceRankMP( true, false, false, true ) );
static_assert( !jkx::PromptForceRankMP( true, false, false, true, false, true ) );
static_assert( jkx::PromptForceRankMP( false, false, false, true, false, true ) );
static_assert( jkx::PromptForceRankMP( true, false, false, true, true, true ) );
static_assert( !jkx::PromptForceRankMP( true, false, false, true, true, false, true ) );
static_assert( !jkx::PromptForceRankMP( false, false, false, true, true, false, false, true ) );
static_assert( !jkx::PromptForceRankMP( true, true, false, true ) );
static_assert( !jkx::PromptForceRankMP( true, false, true, true ) );
static_assert( jkx::forceMenu_t::TeamSide( true, 1 ) == 2 );
static_assert( jkx::forceMenu_t::TeamSide( true, 2 ) == 1 );
static_assert( jkx::forceMenu_t::TeamSide( true, 3 ) == 0 );
static_assert( jkx::forceMenu_t::TeamSide( false, 1 ) == 0 );

namespace {
constexpr bool CheckForceMaskMenu( bool academy ) {
	jkx::forceMenu_t menu;
	menu.academy	 = academy;
	menu.disabled	 = 1 << jkx::forceLoadout_t::Grip;
	menu.presetCount = 3;
	if ( menu.Focusable( jkx::forceMenu_t::Preset ) != academy ||
		 menu.CanAdjust( jkx::forceLoadout_t::Speed, 1 ) != academy ) {
		return false;
	}
	menu.disabled = ( 1 << jkx::forceLoadout_t::Count ) - 1;
	menu.Move( 1 );
	return menu.selected == jkx::forceMenu_t::Commit && !menu.Focusable( jkx::forceMenu_t::Side );
}

static_assert( CheckForceMaskMenu( false ) );
static_assert( CheckForceMaskMenu( true ) );
} // namespace
