// Copyright (C) 2026 JKX
#pragma once
#include "../../jk3mp/SaberHilts.h"

namespace jkx {
inline const char *HiltLabel( const char *name ) {
	// The catalog has nine single and five staff labels. Kyle has a
	// literal proper name in the profile, outside the two feeders.
	for ( int i = 2; i < 16; ++i ) {
		if ( !idStr::Icmp( name, jkx::hiltNames[ i ] ) ) {
			return common->GetLocalizedString( va( "#str_%d", 91200510 + i - 2 ) );
		}
	}
	const idDict *profile = gameLocal.FindEntityDefDict( va( "jk3_saber_%s", name ), false );
	return profile ? profile->GetString( "name" ) : common->GetLocalizedString( "#str_91200524" );
}

}
