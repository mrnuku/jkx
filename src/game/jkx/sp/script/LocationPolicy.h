// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

inline int MatchLocation( const char *location, const char *name ) {
	if ( !location || !location[ 0 ] ) {
		return -1;
	}
	return idStr::Icmp( location, name ) == 0 ? 1 : 0;
}

}
