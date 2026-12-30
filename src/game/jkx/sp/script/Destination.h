// Copyright (C) 2026 JKX
#pragma once

#include "../../../../framework/GameDirPolicy.h"

namespace jkx {
// Loose campaigns have no first-use compiler. Managed sessions prepare the
// scene only after the game hands off the map command. Session verifies the
// winning bank and its dependencies before allowing the actual transition.
inline bool CampaignDestinationAvailable( const idStr &map, const char *leaf ) {
	if ( !idGameDirPolicy::IsPortableSegment( leaf ) ) {
		return false;
	}
	const idStr path	  = idStr( "maps/" ) + map;
	const idStr installed = cvarSystem->GetCVarString( "jkx_managedCampaignMaps" );
	if ( installed.IsEmpty( ) ) {
		return fileSystem->ReadFile( path + ".map", NULL ) > 0 && fileSystem->ReadFile( path + ".proc", NULL ) > 0;
	}
	ID_TIME_T stamp;
	return installed.Find( idStr( "|" ) + map + "|", false ) >= 0 &&
		   fileSystem->ReadFileContentStamp( path + ".map", NULL, &stamp ) > 0 && FS_IsPakMemberContentStamp( stamp );
}
} // namespace jkx
