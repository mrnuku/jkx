// Copyright (C) 2026 JKX
#pragma once

#include <string.h>

namespace jkx {
// G_ImmuneToGas treats carrying the stick as protection. A disarmed
// Noghri loses it, while a different actor using the stick gains it.
inline bool ImmuneToGasJK3( bool actor, bool stick, const char *kind ) {
	if ( !actor || stick ) {
		return true;
	}
	static const char *const immune[] = {
		"hazard_trooper", "atst",	   "gonk",			"sand_creature", "interrogator",   "mark1",
		"mark2",		  "galakmech", "mouse",			"probe",		 "protocol",	   "r2d2",
		"r5d2",			  "remote",	   "seeker",		"sentry",		 "swamp",		   "swamptrooper",
		"tusken",		  "bobafett",  "rockettrooper", "saber_droid",	 "assassin_droid", "vehicle" };
	for ( const char *name : immune ) {
		if ( !strcmp( name, kind ) ) {
			return true;
		}
	}
	return false;
}
}
