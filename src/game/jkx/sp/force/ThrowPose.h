// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Both releases refuse a throw into the floor. The opening portion of
// each front get-up has its own cutoff in remaining torso milliseconds.
inline bool FaceDownThrowSP( const char *legs, const char *torso, int remaining ) {
	return !idStr::Icmp( legs, "BOTH_KNOCKDOWN3" ) ||
		   ( remaining > 400 && !idStr::Icmp( torso, "BOTH_FORCE_GETUP_F1" ) ) ||
		   ( remaining > 900 && !idStr::Icmp( torso, "BOTH_FORCE_GETUP_F2" ) ) ||
		   ( remaining > 500 && !idStr::Icmp( torso, "BOTH_GETUP3" ) ) ||
		   ( remaining > 300 && !idStr::Icmp( torso, "BOTH_GETUP4" ) ) ||
		   ( remaining > 500 && !idStr::Icmp( torso, "BOTH_GETUP5" ) );
}

} // namespace jkx
