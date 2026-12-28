// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

enum class routeLookup_t {
	Search,
	Cached,
	Wait
};

// NAVNEW retries missing endpoints after the hold. Matching the deadline is
// enough to search again, but the hold is renewed only after it has expired.
constexpr routeLookup_t RouteLookupJK3MP( int now, int from, int fromUntil, int to, int toUntil ) {
	if ( ( from < 0 && fromUntil > now ) || ( to < 0 && toUntil > now ) ) {
		return routeLookup_t::Wait;
	}
	return fromUntil > now && toUntil > now ? routeLookup_t::Cached : routeLookup_t::Search;
}

constexpr int RouteCostJK3MP( float first, float last, int path ) {
	// The engine floors the sum of both legs, not the two lengths individually.
	return int( first + last ) + path;
}

constexpr bool RetryRouteJK3MP( bool alternate, int from, int next ) {
	return alternate && from >= 0 && next >= 0 && next != from;
}

struct routeEndpoint_t {
	int spawnId = -1;
	int node	= -1;
	int until	= 0;

	constexpr void Read( int identity, int &index, int &deadline ) const {
		index	 = spawnId == identity ? node : -1;
		deadline = spawnId == identity ? until : 0;
	}
};

struct failedEdge_t {
	int from  = -1;
	int to	  = -1;
	int check = 0;

	constexpr bool Matches( int start, int end ) const {
		return from >= 0 && ( ( from == start && to == end ) || ( from == end && to == start ) );
	}

	constexpr bool Due( int now ) const {
		return from >= 0 && check < now;
	}

	constexpr void Delay( int now, int jitter ) {
		check = now + 1000 + jitter;
	}
};

struct arenaRoute_t {
	int from		= -1;
	int to			= -1;
	int next		= -1;
	int fromUntil	= 0;
	int toUntil		= 0;
	int target		= -1;
	int instance	= -1;
	int failed[ 8 ] = { };
	int checkFailed = 0;

	constexpr bool Failed( int node ) const {
		for ( int entry : failed ) {
			if ( entry == node + 1 ) {
				return true;
			}
		}
		return false;
	}

	constexpr void Fail( int now ) {
		if ( from < 0 || Failed( from ) ) {
			return;
		}
		if ( !checkFailed ) {
			checkFailed = now + 5000;
		}
		for ( int &entry : failed ) {
			if ( !entry ) {
				entry = from + 1;
				return;
			}
		}
		for ( int i = 1; i < 8; ++i ) {
			failed[ i - 1 ] = failed[ i ];
		}
		failed[ 7 ] = from + 1;
	}
};
}
