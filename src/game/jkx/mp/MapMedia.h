// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {
// The two 40MOM banks share the countdown and team cue numbers. Outcast
// also warms the CTY calls in ordinary CTF. Protocol ends at clip 046.
constexpr bool RegisterAnnouncementMP( gameVariant_t variant, int clip, bool team, bool flags ) {
	if ( variant != gameVariant_t::JK2MP && variant != gameVariant_t::JK3MP ) {
		return false;
	}
	if ( ( clip >= 1 && clip <= 6 ) || clip == 10 || ( clip >= 35 && clip <= 38 ) ) {
		return true;
	}
	if ( clip == 32 ) {
		return team || variant == gameVariant_t::JK2MP;
	}
	if ( clip >= 43 && clip <= 46 ) {
		return team;
	}
	if ( clip >= 39 && clip <= 42 ) {
		return flags;
	}
	return variant == gameVariant_t::JK2MP && ( ( flags && clip >= 47 && clip <= 50 ) || clip == 51 || clip == 52 );
}
}
