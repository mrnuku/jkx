// Copyright (C) 2026 JKX
#pragma once

#include "../gamesys/ForceBindings.h"
#include "../gamesys/ForceInput.h"

namespace jkx {
// Academy's campaign and both arenas use the same gfx/mp icon order.
// The Outcast campaign instead uses the original gfx/hud artwork.
constexpr const char *ForceIcon( int power ) {
	constexpr const char *icons[] = { "lt_heal",	  "levitation",	  "speed",		   "push",	   "pull",
									  "lt_telepathy", "dk_grip",	  "dk_l1",		   "dk_rage",  "lt_protect",
									  "lt_absorb",	  "lt_healother", "dk_forceother", "dk_drain", "sight",
									  "saber_attack", "saber_defend", "saber_throw" };
	static_assert( sizeof( icons ) / sizeof( icons[ 0 ] ) == forceLoadout_t::Count );
	return icons[ power ];
}
}
