// Copyright (C) 2026 JKX
// The startup probe runs before the virtual filesystem is available.
// Use the same disk enumeration for probing, map extraction and conversion.
static const char *RetailArchive( bool academy, int slot ) {
	static const char *const commonArchives[] = { "assets0.pk3", "assets1.pk3", "assets2.pk3" };
	return slot == 3 ? ( academy ? "assets3.pk3" : "assets5.pk3" ) : commonArchives[ slot ];
}

static bool SelectArchive( const idStrList &files, const char *name, idStrList &selected, bool required, bool quiet ) {
	int match = -1;
	for ( int i = 0; i < files.Num( ); ++i ) {
		if ( files[ i ].Icmp( name ) != 0 ) {
			continue;
		}
		if ( match >= 0 ) {
			if ( !quiet ) {
				common->Warning( "jkxQ3Convert: case-colliding source archive names for %s", name );
			}
			return false;
		}
		match = i;
	}
	if ( match < 0 ) {
		if ( required && !quiet ) {
			common->Warning( "jkxQ3Convert: missing mod archive %s", name );
		}
		return !required;
	}
	selected.Append( files[ match ] );
	return true;
}

static bool SelectSources( const char *base, bool academy, const idStrList &mods, idStrList &names, bool complete ) {
	names.Clear( );
	idStrList files;
	if ( Sys_ListFiles( base, ".pk3", files ) <= 0 ) {
		return false;
	}
	for ( int i = 0; i < 4; ++i ) {
		if ( !SelectArchive( files, RetailArchive( academy, i ), names, complete, complete ) ) {
			return false;
		}
	}
	if ( names.Num( ) == 0 || names.Num( ) + mods.Num( ) > 32 ) {
		return false;
	}
	for ( int i = 0; i < mods.Num( ); ++i ) {
		const char *mod = mods[ i ];
		if ( !idGameDirPolicy::IsPortableSegment( mod ) || !idStr::CheckExtension( mod, ".pk3" ) ) {
			common->Warning( "jkxQ3Convert: invalid mod archive name" );
			return false;
		}
		for ( int j = 0; j < names.Num( ); ++j ) {
			if ( names[ j ].Icmp( mod ) == 0 ) {
				common->Warning( "jkxQ3Convert: duplicate mod archive %s", mod );
				return false;
			}
		}
		if ( !SelectArchive( files, mod, names, true, false ) ) {
			return false;
		}
	}
	return true;
}

bool RetailArchives( const char *base, bool academy, idStrList &names, bool requireComplete ) {
	const idStrList mods;
	return SelectSources( base, academy, mods, names, requireComplete );
}

bool sourceIndex_t::Open( const char *base, bool academy, const idStrList &mods, const bspSettings_t &limits ) {
	if ( assets.Count( ) || !SelectSources( base, academy, mods, names, false ) ) {
		common->Warning( "jkxQ3Convert: cannot select source PK3s in %s", base );
		return false;
	}
	for ( int i = 0; i < names.Num( ); ++i ) {
		const idStr path = idStr( base ) + "/" + names[ i ];
		idFileLocal file( fileSystem->OpenExplicitFileRead( path ) );
		if ( static_cast<idFile *>( file ) == NULL || !assets.Add( path, file->Length( ), limits ) ) {
			common->Warning( "jkxQ3Convert: source archive failed: %s (error %d, entry %d)", path.c_str( ),
							 int( assets.Diagnostic( ).error ), assets.Diagnostic( ).ordinal );
			assets.Close( );
			return false;
		}
		const archiveView_t *archive = assets.Archive( i );
		// Different layers intentionally replace even case-renamed files.
		// A single layer must give each normalized path one meaning.
		if ( archive->DuplicateCount( ) ) {
			common->Warning( "jkxQ3Convert: %s PK3 member in %s",
							 archive->CollisionCount( ) ? "case-colliding" : "duplicate", path.c_str( ) );
			assets.Close( );
			return false;
		}
	}
	return true;
}
