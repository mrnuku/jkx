// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Academy ST_CheckMoveState uses the order's LOS flag. Snipers and
// grenadiers retain the older scout proximity rule from Outcast.
constexpr bool ScoutReachedSP( bool academyTrooper, bool reached, bool visible, bool stopAtLOS,
							   float distanceSquared ) {
	return reached || ( visible && ( academyTrooper ? stopAtLOS : distanceSquared <= 100.0f * 100.0f ) );
}

constexpr bool MayStopAtSightJK3( bool flank, bool cover, bool clear ) {
	return !flank && !( cover && clear );
}
}
