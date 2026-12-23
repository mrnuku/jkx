#pragma once
#include "SiegeLoadout.h"

namespace jkx {
inline int RequestedSiegeClassJK3MP( idPlayer &player, const idDict &map, int side ) {
	const int	  count	  = map.GetInt( va( "siege%d_classCount", side ) );
	const idDict *info	  = player.GetUserInfo( );
	const char	 *request = info ? info->GetString( "siegeclass" ) : "";
	// Never form a declaration key from client input. The authoritative team
	// can change between the request and a reinforcement spawn.
	int requested = 0;
	for ( int i = 1; i <= count && i <= 16; ++i ) {
		const char *name = map.GetString( va( "siege%d_class%d_name", side, i ) );
		if ( name[ 0 ] && !idStr::Icmp( request, name ) ) {
			requested = i;
			break;
		}
	}
	return SiegeClassSlot( count, requested, player.spectating );
}
}
