// Copyright (C) 2026 JKX
#pragma once
#include "../../hud/MenuCondition.h"

namespace jkx {
// Raven's Menu_HandleKey checks the binding before treating Tab as
// navigation. HandleObjectiveInput already consumes the scores press
// from usercmd, so the session must not toggle the datapad a second time.
constexpr bool DatapadToggleSP( const char *binding ) {
	return MenuEqual( binding, "_impulse19" ) || MenuEqual( binding, "_showScores" );
}

// UI_DataPadMenu gives a new power precedence even when a new
// objective is waiting. The normal entry always opens Mission.
constexpr int DatapadStartSP( bool newPower ) {
	return newPower ? 3 : 0;
}

// Menus_ActivateByName opens instructions on both first-tier pages.
// Returning from the native confirmation does not reopen the weapon menu.
constexpr bool CampaignInstructionsJK3SP( int story, bool force, bool weapons, bool fromConfirm ) {
	return story == 1 && ( force || ( weapons && !fromConfirm ) );
}

// Only an enabled row can regain focus after a modal closes.
constexpr int RestoreFocusJK3SP( int cursor, int count, unsigned int enabled ) {
	if ( cursor >= 0 && cursor < count && ( enabled & ( 1u << cursor ) ) ) {
		return cursor;
	}
	for ( int i = 0; i < count; ++i ) {
		if ( enabled & ( 1u << i ) ) {
			return i;
		}
	}
	return -1;
}

// Resume the next owned slot after the previous selection, even if
// a pickup or a script changed the number of entries in the strip.
constexpr int NextDatapadIndexSP( int previous, int ordinal, int index, int candidate ) {
	return candidate < 0 && ordinal > previous ? index : candidate;
}
}
