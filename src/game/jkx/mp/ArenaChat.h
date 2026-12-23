#pragma once
#include "../GameVariant.h"

namespace jkx {
constexpr int ARENA_TELL_TEXT = 255;

// These are the seven authored player chat payloads, indexed by gc.
// Both releases accepted one past the table. Follow OpenJK's bounds check.
constexpr const char *ArenaOrderMP( int order ) {
	const char *orders[] = { "hold your position", "hold this position", "come here", "cover me",
							 "guard location",	   "search and destroy", "report" };
	return order >= 0 && order < 7 ? orders[ order ] : nullptr;
}

constexpr bool ArenaChatRecipientMP( gameVariant_t variant, bool duel, bool siege, bool senderWatching,
									 bool recipientWatching ) {
	// Academy explicitly removed Outcast's tournament silence. Siege
	// also treats players waiting to respawn as temporary spectators.
	return !senderWatching || recipientWatching ||
		   !( ( variant == gameVariant_t::JK2MP && duel ) || ( variant == gameVariant_t::JK3MP && siege ) );
}

constexpr bool ArenaTellEchoMP( bool order, bool self, bool bot ) {
	// gc calls G_Say twice unconditionally. Only tell suppresses duplicates.
	return order || ( !self && !bot );
}
} // namespace jkx
