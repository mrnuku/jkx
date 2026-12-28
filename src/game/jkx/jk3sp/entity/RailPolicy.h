// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Raven g_rail.cpp snaps halfway cases toward zero, including on the negative side of the map.
constexpr int RailSnap( int coordinate, int grid ) {
	const int offset = coordinate % grid;
	if ( offset > grid / 2 ) {
		return coordinate - offset + grid;
	}
	if ( offset < -grid / 2 ) {
		return coordinate - offset - grid;
	}
	return coordinate - offset;
}

constexpr bool RailAvailable( int now, int end, int start, bool center, bool locked ) {
	return now >= end && now >= start && !( center && locked );
}

constexpr unsigned int RailMask( int column, int width ) {
	return ( ( 1u << width ) - 1u ) << column;
}

constexpr int RailEraseRow( int row, int rows ) {
	return ( row + rows - 10 % rows ) % rows;
}

constexpr bool RailPassingSound( bool outside, bool active, bool played, bool support, int rows, float distance,
								 float dot ) {
	if ( !outside || !active || played ) {
		return false;
	}
	return support ? distance < 2500 || ( rows > 10 && distance < 3000 ) : distance < 1500 && dot > -0.45f;
}

} // namespace jkx
