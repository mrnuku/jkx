// Copyright (C) 2026 JKX
#include "../../../framework/GameDirPolicy.h"
#include "../../mp/MapDatabaseHost.h"

namespace jkx {

static void ChangeArenaJK3MP( const idStr &map ) {
	if ( map.IsEmpty( ) || map[ 0 ] == '+' || !idGameDirPolicy::IsPortableSegment( map ) ) {
		gameLocal.Warning( "Invalid arena target_level_change mapname '%s'", map.c_str( ) );
		return;
	}
	// Scope the authored short name to the current map directory. Only the
	// database-selected server map changes, never the campaign session.
	idStr path = gameLocal.GetMapName( );
	path.StripFilename( );
	path.StripLeading( "maps/" );
	path.AppendPath( map );
	const idDict *decl	 = MultiplayerResolveMapDecl( path );
	const idStr	  source = idStr( "maps/" ) + path;
	idStr		  detail;
	if ( !decl || idStr::Icmp( decl->GetString( "title" ), "jk3" ) || !mpMapHost.Supports( path, gameLocal.gameType ) ||
		 fileSystem->ReadFile( source + ".map", NULL ) <= 0 || fileSystem->ReadFile( source + ".proc", NULL ) <= 0 ||
		 !gameLocal.mpGame.ServerSetMap( path, detail ) ) {
		gameLocal.Warning( "Unavailable arena target_level_change destination '%s'", path.c_str( ) );
	}
}

}
