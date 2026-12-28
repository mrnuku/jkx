// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {
constexpr bool RegularDuelQueueMP( gameVariant_t variant, bool managed, bool power ) {
	return !managed && !power && ( variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP );
}

// G_InitSessionData seats the first pair directly. Only the spectators
// considered later by AddTournamentPlayer face Academy's extra checks.
constexpr bool DuelAdmissionMP( gameVariant_t variant, bool direct, bool talking, int now, int entered, bool pingOK ) {
	return variant != gameVariant_t::JK3MP || direct || ( !talking && now - entered >= 500 && pingOK );
}

// A retained position is one-based. Reinsert by previous rank rather
// than client slot so reconnect order cannot rearrange the waiting line.
constexpr bool DuelQueueBeforeMP( int position, int other ) {
	return position > 0 && ( other <= 0 || position < other );
}
}
