// Copyright (C) 2026 JKX
#pragma once
#include "SiegeLoadout.h"

namespace jkx {
inline int FindSiegeClassJK3MP( const idDict &map, int side, const char *request ) {
	const int count = map.GetInt( va( "siege%d_classCount", side ) );
	// Never form a declaration key from client input. The authoritative team
	// can change between the request and a reinforcement spawn.
	for ( int i = 1; i <= count && count <= 16; ++i ) {
		const char *name = map.GetString( va( "siege%d_class%d_name", side, i ) );
		if ( name[ 0 ] && !idStr::Icmp( request, name ) &&
			 map.GetInt( va( "siege%d_class%d_index", side, i ), "-1" ) >= 0 ) {
			return i;
		}
	}
	return 0;
}

inline int RequestedSiegeClassJK3MP( idPlayer &player, const idDict &map, int side ) {
	const int	  count	  = map.GetInt( va( "siege%d_classCount", side ) );
	const idDict *info	  = player.GetUserInfo( );
	const char	 *request = info ? info->GetString( "siegeclass" ) : "";
	return SiegeClassSlot( count, FindSiegeClassJK3MP( map, side, request ), player.spectating );
}
}
