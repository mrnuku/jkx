// Copyright (C) 2026 JKX
static void DemoCollectDirectory( demoScan_t &paths, int depth ) {
	DemoCollectFiles( paths );

	if ( !jkx::ScanDemoChildren( depth, paths.folders, paths.files.Num( ) ) ) {
		return;
	}
	const idStr parent	 = paths.directory;
	idFileList *children = fileSystem->ListFiles( parent, "/", true, false );
	if ( !children ) {
		return;
	}
	for ( int i = 0; i < children->GetNumFiles( ); ++i ) {
		if ( !jkx::ScanDemoChildren( depth, paths.folders, paths.files.Num( ) ) ) {
			break;
		}
		const char *leaf = children->GetFile( i );
		if ( !idGameDirPolicy::IsPortableSegment( leaf ) ) {
			continue;
		}
		paths.directory = parent + "/" + leaf;
		if ( paths.directory.Length( ) >= MAX_OSPATH || !DemoPathIsSafe( paths.directory ) ) {
			continue;
		}
		++paths.folders;
		DemoCollectDirectory( paths, depth + 1 );
	}
	fileSystem->FreeFileList( children );
	paths.directory = parent;
}

static bool Session_CollectDemoTree( demoScan_t &paths ) {
	if ( idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) ) {
		return false;
	}
	// The shared front end has no loaded map title. Retain the root-first
	// Outcast scan, then include Academy subfolders for the JKX package.
	DemoCollectDirectory( paths, 0 );
	return true;
}
