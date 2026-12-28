// Copyright (C) 2026 JKX
#pragma once

#include "../../GameVariant.h"

namespace jkx {
// Tournament arenas share compiled functions. Only a full map restart
// can discard the program while another arena still has live callbacks.
constexpr bool RetainArenaProgramJK3MP( gameVariant_t variant, bool server, int instance, bool arenaScript ) {
	return variant == gameVariant_t::JK3MP && server && instance >= 0 && arenaScript;
}

// Missing receivers cannot survive spawn ID reuse. Keep live waits
// on other arenas, regardless of which arena started the callback.
constexpr bool RetainArenaCallbackJK3MP( int restarting, int receiver ) {
	return receiver >= 0 && receiver != restarting;
}
}
