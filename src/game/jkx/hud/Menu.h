// Copyright (C) 2026 JKX
#pragma once
#include "../GameVariant.h"

namespace jkx {

// Both campaign commands reload the active list. Academy MP gets
// loadhud from OpenJK; Outcast MP only resets its display context.
constexpr const char *HudReloadCommand( gameVariant_t variant ) {
	switch ( variant ) {
		case gameVariant_t::JK2SP:
			return "reloadFile def/jk2_hud_menu.def";
		case gameVariant_t::JK3SP:
		case gameVariant_t::JK3MP:
			return "reloadFile def/jk3_classic.def";
		default:
			return nullptr;
	}
}

constexpr const char *SelectorMenu( bool force, bool inventory ) {
	return inventory ? "inventoryselecthud" : force ? "forceselecthud" : "weaponselecthud";
}

} // namespace jkx
