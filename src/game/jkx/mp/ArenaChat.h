// Copyright (C) 2026 JKX
#pragma once
#include "../GameVariant.h"

namespace jkx {
constexpr int ARENA_TELL_TEXT	  = 255;
constexpr int ARENA_TELL_ATTACKER = 255; // Reserved recipient byte, never a player slot.

// CG_ScanForCrosshairEntity belongs to the displayed view. A spectator
// follows another player's eyes but still speaks from the local slot.
constexpr int ChatViewSlotMP( int local, bool spectator, int followed ) {
	return spectator ? followed : local;
}

// A hit can arrive from outside the PVS. The server validates the full
// generation on text delivery. VCHAT only carries a slot, so require a
// locally matching generation before issuing a directed voice request.
constexpr bool AttackerRecipientMP( int slot, int clients, int captured, int current, bool voice ) {
	return slot >= 0 && slot < clients && captured != -1 && ( current == captured || ( !voice && current == -1 ) );
}

constexpr bool ArenaChatMP( gameVariant_t variant ) {
	return variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP;
}

// CG_RemoveChatEscapeChar removes Raven's chat separators before display.
constexpr void RemoveChatEscapeMP( char *line ) {
	int write = 0;
	for ( int i = 0; line[ i ]; ++i ) {
		if ( line[ i ] != '\x19' ) {
			line[ write++ ] = line[ i ];
		}
	}
	line[ write ] = '\0';
}

// Bound pastes to the native text field. A typed tell transmits its
// recipient separately, so only the text consumes these bytes.
constexpr int ChatPrefixBytesMP( const char *text, int length, int limit ) {
	if ( length <= limit ) {
		return length;
	}
	while ( limit > 0 && ( static_cast<unsigned char>( text[ limit ] ) & 0xC0 ) == 0x80 ) {
		--limit;
	}
	if ( limit > 0 && text[ limit - 1 ] == '^' ) {
		--limit;
	}
	return limit;
}

constexpr bool CrosshairRecipientMP( int slot, int clients, int observed, int now, bool order ) {
	// CG_TargetCommand_f tests !targetNum, unlike the tells' -1 test.
	return slot >= ( order ? 1 : 0 ) && slot < clients && now >= observed && now - observed <= 1000;
}

constexpr bool AttackerRequestMP( int target, int spawnId, int order ) {
	return target == ARENA_TELL_ATTACKER && spawnId == -1 && order == ARENA_TELL_TEXT;
}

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
