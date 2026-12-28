// Copyright (C) 2026 JKX
#pragma once

#include "PrivateDuel.h"

namespace jkx {
// The replicated value uses zero as the inactive sentinel. Keep slot
// zero available as an opponent in every trace and command replay.
inline int DuelOpponentMP( const idEntity &actor ) {
	return actor.spawnArgs.GetInt( "privateDuelOpponent" ) - 1;
}

inline bool DuelIsolatedMP( const idEntity &first, const idEntity &second ) {
	return DuelIsolatedMP( first.entityNumber, DuelOpponentMP( first ), second.entityNumber, DuelOpponentMP( second ) );
}

inline bool DuelIgnoresShotMP( const idEntity &target, const idEntity *shooter ) {
	return DuelIgnoresShotMP( DuelOpponentMP( target ), shooter ? shooter->entityNumber : -1 );
}
} // namespace jkx
