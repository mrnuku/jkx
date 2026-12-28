// Copyright (C) 2026 JKX
#pragma once

// A compiled world includes its own hulls, inline numbers, aliases and routes.
// Keep the public map name stable when selecting a different physical world.
namespace q3converter {
namespace submap {
enum variant_t {
	DEFAULT_WORLD,
	EASY,
	MEDIUM,
	HARD,
	FREE,
	HOLOCRON,
	MASTER,
	DUEL,
	POWER_DUEL,
	TEAM,
	SIEGE,
	CAPTURE,
	COUNT
};

inline const char *Suffix( variant_t variant ) {
	static const char *const names[] = {
		"",			  "__bsp_easy",		 "__bsp_medium", "__bsp_hard",	"__bsp_ffa", "__bsp_holocron", "__bsp_master",
		"__bsp_duel", "__bsp_powerduel", "__bsp_team",	 "__bsp_siege", "__bsp_ctf" };
	return names[ variant ];
}

inline variant_t Skill( int skill ) {
	return skill <= 0 ? EASY : skill == 1 ? MEDIUM : HARD;
}

inline variant_t Arena( bool capture, bool duel, bool power, bool team, bool siege, int special ) {
	if ( capture ) {
		return CAPTURE;
	}
	if ( duel ) {
		return power ? POWER_DUEL : DUEL;
	}
	if ( team ) {
		return siege ? SIEGE : TEAM;
	}
	return special == 1 ? HOLOCRON : special == 2 ? MASTER : FREE;
}
}
}
