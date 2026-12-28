// Copyright (C) 2026 JKX
#pragma once

namespace q3converter {
// CNavigator::Load accepts empty duel graphs. Check the original BSP checksum
// before WriteWaypoints validates the nodes, edges, ranks and failed-edge tail.
// A matching header with a truncated payload must reach structural validation.
constexpr bool UseArenaWaypoints( const unsigned char *data, int length, unsigned checksum ) {
	if ( !data || length < 8 || data[ 0 ] != '5' || data[ 1 ] != 'V' || data[ 2 ] != 'N' || data[ 3 ] != 'J' ) {
		return false;
	}
	const unsigned source = unsigned( data[ 4 ] ) | ( unsigned( data[ 5 ] ) << 8 ) | ( unsigned( data[ 6 ] ) << 16 ) |
							( unsigned( data[ 7 ] ) << 24 );
	return source == checksum;
}
} // namespace q3converter
