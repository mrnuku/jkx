// Copyright (C) 2026 JKX
#pragma once

#include "TargetPolicy.h"

namespace jkx {

inline bool ExpireOriginMarker( idEntity &marker ) {
	const char *type = marker.spawnArgs.GetString( "source_class" );
	if ( idStr::Icmp( type, "info_null" ) && idStr::Icmp( type, "func_group" ) ) {
		return false;
	}
	const gameVariant_t variant = GameVariant( marker.GetGameTitle( ), gameLocal.isMultiplayer );
	if ( variant == gameVariant_t::NONE ) {
		return false;
	}
	const int lifetime = NullMarkerLifetime( variant, marker.spawnArgs.GetInt( "spawnflags" ) );
	if ( !lifetime ) {
		// Native removal is deferred until Spawn returns. The name must
		// already be unavailable to other entities linking in this frame.
		marker.spawnArgs.Delete( "source_targetname" );
		marker.spawnArgs.Delete( "source_script_targetname" );
	}
	marker.PostEventMS( &EV_Remove, lifetime );
	return true;
}

} // namespace jkx
