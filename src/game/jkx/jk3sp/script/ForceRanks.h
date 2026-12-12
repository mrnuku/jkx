#pragma once

namespace jkx {
// Academy initialization can clear these ranks. Positive ranks need executable powers.
inline const char *ClearForceRankJK3( const char *field ) {
	const char *rankKey = NULL;
	if ( idStr::Icmp( field, "SET_FORCE_ABSORB_LEVEL" ) == 0 ) {
		rankKey = "force_absorb_level";
	} else if ( idStr::Icmp( field, "SET_FORCE_DRAIN_LEVEL" ) == 0 ) {
		rankKey = "force_drain_level";
	} else if ( idStr::Icmp( field, "SET_FORCE_PROTECT_LEVEL" ) == 0 ) {
		rankKey = "force_protect_level";
	} else if ( idStr::Icmp( field, "SET_FORCE_RAGE_LEVEL" ) == 0 ) {
		rankKey = "force_rage_level";
	} else if ( idStr::Icmp( field, "SET_FORCE_SIGHT_LEVEL" ) == 0 ) {
		rankKey = "force_sight_level";
	}
	return rankKey;
}
} // namespace jkx
