// Copyright (C) 2026 JKX
#pragma once

#include "BeastTiming.h"

namespace jkx {

// AI_Rancor and AI_Wampa independently list these same heavy and mechanical
// exceptions. Other non-humanoids are not categorically immune to grabs.
inline bool BeastStaggerClassJK3( const char *kind ) {
	return idStr::Icmp( kind, "rancor" ) && idStr::Icmp( kind, "atst" );
}

inline bool BeastGrabClassJK3( const char *kind ) {
	static const char *const excluded[] = { "galakmech", "galak_mech", "gonk",		   "r2d2",	 "r5d2",
											"mark1",	 "mark2",	   "mouse",		   "probe",	 "seeker",
											"remote",	 "sentry",	   "interrogator", "vehicle" };
	for ( const char *name : excluded ) {
		if ( !idStr::Icmp( kind, name ) ) {
			return false;
		}
	}
	return BeastStaggerClassJK3( kind );
}

} // namespace jkx
