// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// FPTable has different numeric orders in the campaign and arena. Compare
// the authored names so repeated restrictions survive either import path.
inline bool SaberRestrictsPower( const idDict *hilt, const char *power ) {
	if ( !hilt ) {
		return false;
	}
	for ( int i = 1;; ++i ) {
		const char *name = hilt->GetString( i == 1 ? "forceRestrict" : va( "forceRestrict%d", i ) );
		if ( !*name ) {
			return false;
		}
		if ( !idStr::Icmp( name, power ) ) {
			return true;
		}
	}
}

} // namespace jkx
