// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"
#include "../../mp/Moderation.h"

namespace jkx {
constexpr bool LogClientInfoJK3MP( gameVariant_t variant, bool client, bool enabled ) {
	return !client && enabled && variant == gameVariant_t::JK3MP;
}

// Raven logs CS_PLAYERS, not the incoming userinfo. Project only the
// corresponding public fields, even if a server disables validation.
template<class info_t> inline void PublicClientInfoJK3MP( mpModLogLine_t &line, const info_t &info, bool siege ) {
	line.length	   = 0;
	line.truncated = false;
	MPModLogRaw( line, "{\"n\":\"" );
	MPModLogValue( line, info.GetString( "ui_name" ) );
	MPModLogRaw( line, "\"" );
	MPModLogString( line, "t", info.GetString( "ui_team" ) );
	MPModLogString( line, "model", info.GetString( "model" ) );
	MPModLogString( line, "c1", info.GetString( "color1" ) );
	MPModLogString( line, "c2", info.GetString( "color2" ) );
	MPModLogString( line, "hc", info.GetString( "ui_handicap" ) );
	if ( siege ) {
		MPModLogString( line, "siegeclass", info.GetString( "siegeclass" ) );
	}
	MPModLogString( line, "st", info.GetString( "saber1" ) );
	MPModLogString( line, "st2", info.GetString( "saber2" ) );
	MPModLogEnd( line );
}
} // namespace jkx
