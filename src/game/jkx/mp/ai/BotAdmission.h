// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr int MinimumPlayersJK2( int wanted, int slots, bool teams ) {
	const int capacity = teams ? slots / 2 : slots;
	return wanted < capacity ? wanted : capacity - 1;
}

// G_CheckBotSpawn walks queue order, not client number. Occupying a slot
// reserves the personality immediately, but ClientBegin is still pending.
struct botSpawnQueue_t {
	struct entry_t {
		int slot;
		int deadline;
	};

	entry_t entries[ 16 ] = { };

	constexpr bool Add( int slot, int now, int delay ) {
		if ( delay <= 0 || now < 0 || delay > 2147483647 - now ) {
			return false;
		}
		for ( entry_t &entry : entries ) {
			if ( !entry.deadline ) {
				entry.slot	   = slot;
				entry.deadline = now + delay;
				return true;
			}
		}
		return false;
	}

	constexpr bool Cancel( int slot ) {
		for ( entry_t &entry : entries ) {
			if ( entry.deadline && entry.slot == slot ) {
				entry.deadline = 0;
				return true;
			}
		}
		return false;
	}

	constexpr int Due( int now ) const {
		int count = 0;
		for ( const entry_t &entry : entries ) {
			if ( entry.deadline && entry.deadline <= now ) {
				count++;
			}
		}
		return count;
	}
};
}
