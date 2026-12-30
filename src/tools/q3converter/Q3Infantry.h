// Copyright (C) 2026 JKX
#pragma once

namespace q3converter {

inline constexpr const char *const outcastInfantry[] = { "stormtrooper", "stormtrooper2", "stofficer",
														 "stofficeralt", "stcommander",	  "rockettrooper",
														 "swamptrooper", "swamptrooper2" };

// SP_NPC_Stormtrooper overwrites NPC_type even for the officer alias.
// The old rocket flag equips a stormtrooper, not the jetpack class.
constexpr const char *StormProfile( int flags ) {
	return flags & 8   ? "rockettrooper"
		   : flags & 4 ? "stofficeralt"
		   : flags & 2 ? "stcommander"
		   : flags & 1 ? "stofficer"
					   : "storm_pair";
}

}
