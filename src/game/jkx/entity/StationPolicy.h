#pragma once

namespace jk2 {
// g_misc.cpp uses setTime < level.time for both kinds of converter.
inline bool StationReady( int now, int setTime ) {
	return setTime < now;
}

inline int StationDeadline( int now, bool running ) {
	return now + ( running ? 100 : 1000 );
}

// Shield charge pays only the deficit. Ammo pays once for all receiving pools.
inline int StationPacket( int count, int deficit = 4 ) {
	const int packet = count < 4 ? count : 4;
	if ( deficit <= 0 || packet <= 0 ) {
		return 0;
	}
	return deficit < packet ? deficit : packet;
}
} // namespace jk2
