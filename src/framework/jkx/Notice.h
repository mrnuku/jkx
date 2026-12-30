// Copyright (C) 2026 JKX
#pragma once
#include "Home.h"

namespace jkx {

// Only single-action notices have a counterpart in Raven's error.menu.
// Preserve the current page identity when the selected server differs from si_map.
inline int ClassicNoticeTitle( const char *gameDir, const char *style, const idDict *page, const char *map ) {
	if ( idStr::Icmp( gameDir, "jkx" ) || idStr::Icmp( style, "classic" ) ) {
		return 0;
	}
	if ( page ) {
		const idDict &data = *page;
		const int	  home = ParseHome( data.GetString( "jedi.variant" ) ).title;
		if ( home ) {
			return home;
		}
		for ( const char *key : { "jk.load", "jk.bindTitle", "jk.deviceTitle" } ) {
			const int value = data.GetInt( key );
			if ( value == 2 || value == 3 ) {
				return value;
			}
		}
		for ( const char *key : { "join.info.academy", "create.draft.academy", "play.academy", "jk.academy" } ) {
			if ( data.FindKey( key ) ) {
				return data.GetBool( key ) ? 3 : 2;
			}
		}
	}
	if ( !idStr::Icmpn( map, "jk3/", 4 ) ) {
		return 3;
	}
	if ( !idStr::Icmpn( map, "jk2/", 4 ) ) {
		return 2;
	}
	return 0;
}

} // namespace jkx
