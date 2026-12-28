// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Preserve the numeric slots used by the ICARUS-to-SDK event interface.
inline constexpr const char *behaviorOrders[] = { "",		   "bs_default", "bs_follow_leader", "bs_wait", "bs_remove",
												  "bs_noclip", "bs_sleep",	 "bs_cinematic",	 "bs_jump", "bs_search",
												  "bs_wander", "bs_flee",	 "bs_advance_fight" };
inline constexpr int		 NumBehaviorOrders = sizeof( behaviorOrders ) / sizeof( behaviorOrders[ 0 ] );

inline int BehaviorOrderIndex( const char *name, bool academy, bool multiplayer ) {
	// G_ActivateBehavior consults BSTable only on NPCs. BS_WAIT is
	// internal and only Academy SP exposes BS_FLEE in that table.
	if ( !name || ( multiplayer && !academy ) ) {
		return 0;
	}
	for ( int i = 1; i < NumBehaviorOrders; ++i ) {
		if ( i == 3 || ( i == 11 && ( !academy || multiplayer ) ) ) {
			continue;
		}
		if ( !idStr::Icmp( name, behaviorOrders[ i ] ) ) {
			return i;
		}
	}
	return 0;
}
}
