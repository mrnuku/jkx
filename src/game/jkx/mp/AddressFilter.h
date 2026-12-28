// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Both releases use a zero byte as a wildcard, even in the middle.
// OpenJK's later '*' notation and literal zero have different semantics.
struct addressFilterMP_t {
	unsigned mask	 = 0;
	unsigned compare = 0;

	constexpr bool Matches( unsigned address ) const {
		return ( address & mask ) == compare;
	}
};

// Keep network byte order explicit. Never turn an overflowing octet into
// a wildcard by narrowing it to a byte.
constexpr bool StringToFilterMP( const char *text, addressFilterMP_t &out, bool endpoint = false ) {
	addressFilterMP_t result;
	for ( int shift = 24; shift >= 0; shift -= 8 ) {
		if ( !text || *text < '0' || *text > '9' ) {
			return false;
		}
		unsigned value = 0;
		do {
			value = value * 10 + ( *text++ - '0' );
			if ( value > 255 ) {
				return false;
			}
		} while ( *text >= '0' && *text <= '9' );
		if ( value ) {
			result.mask |= 255u << shift;
			result.compare |= value << shift;
		}
		if ( !*text || ( endpoint && *text == ':' ) ) {
			if ( endpoint && shift != 0 ) {
				return false;
			}
			out = result;
			return true;
		}
		if ( *text++ != '.' ) {
			return false;
		}
	}
	return false;
}

constexpr bool FilterDeniedMP( bool match, bool filterBan ) {
	return match == filterBan;
}

struct addressListMP_t {
	static constexpr int	  capacity = 1024;
	static constexpr unsigned unused   = 0xffffffffu;
	addressFilterMP_t		  entries[ capacity ];
	int						  count = 0;

	// Raven preserves duplicate entries and reuses the first removed slot.
	constexpr bool Add( const addressFilterMP_t &filter ) {
		for ( int i = 0; i < count; ++i ) {
			if ( entries[ i ].compare == unused ) {
				entries[ i ] = filter;
				return true;
			}
		}
		if ( count == capacity ) {
			return false;
		}
		entries[ count++ ] = filter;
		return true;
	}

	constexpr bool Remove( const addressFilterMP_t &filter ) {
		for ( int i = 0; i < count; ++i ) {
			if ( entries[ i ].mask == filter.mask && entries[ i ].compare == filter.compare ) {
				entries[ i ].compare = unused;
				return true;
			}
		}
		return false;
	}

	constexpr bool Denies( const char *from, bool filterBan ) const {
		// Native IPv6 and loopback names have no IPv4 bytes. Like Raven's
		// "localhost", only the all-wildcard rule can match those endpoints.
		addressFilterMP_t address;
		StringToFilterMP( from, address, true );
		for ( int i = 0; i < count; ++i ) {
			if ( entries[ i ].compare != unused && entries[ i ].Matches( address.compare ) ) {
				return FilterDeniedMP( true, filterBan );
			}
		}
		return FilterDeniedMP( false, filterBan );
	}
};

bool FilterPacketMP( const char *from );

} // namespace jkx
