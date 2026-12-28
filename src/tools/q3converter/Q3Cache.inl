// Copyright (C) 2026 JKX
// This record describes compatibility only. A matching key permits reuse
// only after the package writer verifies the physical artifact as well.
static constexpr int MAX_CACHE_BYTES = 64 * 1024 * 1024;

static bool CacheHex( const idStr &value ) {
	return value.Length( ) == 64 && strspn( value, "0123456789abcdef" ) == 64;
}

static bool WriteCacheText( idFile &file, const idStr &line ) {
	return line.Length( ) <= MAX_CACHE_BYTES - file.Tell( ) &&
		   file.Write( line.c_str( ), line.Length( ) ) == line.Length( );
}

static bool CacheField( idFile &file, const idStr &field ) {
	if ( field.IsEmpty( ) || field.Length( ) > 1024 || strpbrk( field, "\"\r\n\t" ) ) {
		return false;
	}
	return WriteCacheText( file, idStr( " \"" ) + field + "\"" );
}

static bool EncodeCache( const char *title, const jobGraph_t &graph, const idList<int> &ordered, const idStrList &keys,
						 idFile_Memory &file ) {
	file.SetGranularity( 1024 * 1024 );
	if ( !WriteCacheText( file, idStr( "jkxCache 1 " ) + title + "\n" ) ) {
		return false;
	}
	for ( int i = 0; i < ordered.Num( ); ++i ) {
		const int			   index = ordered[ i ];
		const conversionJob_t &job	 = graph.Job( index );
		if ( !WriteCacheText( file, "job" ) || !CacheField( file, job.output ) || !CacheField( file, job.source ) ||
			 !CacheField( file, job.handler ) || !CacheField( file, va( "%d", job.tier ) ) ||
			 !CacheField( file, job.sourceDigest ) || !CacheField( file, job.settings ) ||
			 !CacheField( file, keys[ index ] ) || !WriteCacheText( file, " {" ) ) {
			return false;
		}
		for ( int j = 0; j < job.dependencies.Num( ); ++j ) {
			if ( !CacheField( file, job.dependencies[ j ] ) ) {
				return false;
			}
		}
		if ( !WriteCacheText( file, " }\n" ) ) {
			return false;
		}
	}
	char digest[ 65 ];
	HashSourceBytes( reinterpret_cast<const byte *>( file.GetDataPtr( ) ), file.Length( ), digest );
	return WriteCacheText( file, idStr( "complete \"" ) + digest + "\"\n" );
}

static bool CachedField( idLexer &lexer, idToken &value ) {
	return lexer.ReadToken( &value ) && value.type == TT_STRING && value.Length( ) > 0 && value.Length( ) <= 1024 &&
		   !strpbrk( value, "\"\r\n\t" );
}

// Read source-specific settings from the previous conversion, but obtain
// the current recipe, lighting and manifest policy from this executable.
static bool RestoreJob( const char *title, jobGraph_t &graph, idLexer &lexer, idStrList &prior ) {
	idToken output;
	idToken source;
	idToken handler;
	idToken tier;
	idToken digest;
	idToken settings;
	idToken key;
	if ( !CachedField( lexer, output ) || !CachedField( lexer, source ) || !CachedField( lexer, handler ) ||
		 !CachedField( lexer, tier ) || tier.Length( ) != 1 || tier[ 0 ] < '0' || tier[ 0 ] > '2' ||
		 !CachedField( lexer, digest ) || !CacheHex( digest ) || !CachedField( lexer, settings ) ||
		 !CachedField( lexer, key ) || !CacheHex( key ) || !lexer.ExpectTokenString( "{" ) ||
		 graph.Find( output ) >= 0 ) {
		return false;
	}
	char path[ 512 ];
	if ( !archiveView_t::Normalize( source, path ) || source != path ) {
		return false;
	}
	if ( !output.Cmpn( "maps/", 5 ) ) {
		idStr name = output.c_str( ) + 5;
		name.StripFileExtension( );
		const mapEntry_t *map = FindMap( name, "sp", false );
		if ( !map || source != map->source ) {
			return false;
		}
		settings = SceneSettings( *map );
	}
	if ( !graph.Add( output, source, handler, tier[ 0 ] - '0' ) ||
		 !BindProduct( graph, title, output, digest, settings ) ) {
		return false;
	}
	idToken dep;
	while ( lexer.ReadToken( &dep ) ) {
		if ( dep.type == TT_PUNCTUATION && dep == "}" ) {
			prior.Append( key );
			return true;
		}
		// Producers precede their consumers in the serialized order.
		const int producer = graph.Find( dep );
		if ( dep.type != TT_STRING || producer < 0 || producer >= prior.Num( ) || !graph.Require( output, dep ) ) {
			return false;
		}
	}
	return false;
}

static bool DecodeCache( const char *title, char *data, int length, jobGraph_t &graph, idStrList &prior ) {
	// The final digest covers the exact serialized body, including all
	// dependency edges. Reject truncation even at a valid record boundary.
	const int trailer = 10 + 64 + 2;
	if ( length <= trailer || length > MAX_CACHE_BYTES || memchr( data, 0, length ) ) {
		return false;
	}
	const int size = length - trailer;
	char	  digest[ 65 ];
	HashSourceBytes( reinterpret_cast<const byte *>( data ), size, digest );
	const idStr expected = idStr( "complete \"" ) + digest + "\"\n";
	if ( expected.Length( ) != trailer || memcmp( data + size, expected.c_str( ), trailer ) ) {
		return false;
	}
	data[ size ] = 0;
	idLexer lexer( LEXFL_NOFATALERRORS | LEXFL_NOSTRINGESCAPECHARS | LEXFL_NOSTRINGCONCAT );
	if ( !lexer.LoadMemory( data, size, "JKX conversion cache" ) || !lexer.ExpectTokenString( "jkxCache" ) ||
		 !lexer.ExpectTokenString( "1" ) || !lexer.ExpectTokenString( title ) ) {
		return false;
	}
	idToken token;
	while ( lexer.ReadToken( &token ) ) {
		if ( token != "job" || !RestoreJob( title, graph, lexer, prior ) ) {
			return false;
		}
	}
	return !lexer.HadError( ) && graph.Count( ) > 0 && graph.Count( ) == prior.Num( );
}

static bool PublishCacheFile( const idStr &output, idFile_Memory &file ) {
	const idStr pending = output + ".pending";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
		return false;
	}
	bool ok = false;
	{
		idFileLocal writer( fileSystem->OpenFileWrite( pending ) );
		if ( static_cast<idFile *>( writer ) == NULL ) {
			return false;
		}
		ok = writer->Write( file.GetDataPtr( ), file.Length( ) ) == file.Length( ) && writer->Sync( );
	}
	if ( !ok || !fileSystem->PromoteFile( pending, output ) ) {
		fileSystem->RemoveFileChecked( pending );
		return false;
	}
	return true;
}

static bool ReportCache( const char *title, const jobGraph_t &graph, const idList<int> &ordered, const idStrList &keys,
						 const idStrList *prior ) {
	idDict owners;
	if ( !OwnerKeys( graph, keys, owners ) ) {
		return false;
	}
	idFile_Memory report;
	report.SetGranularity( 1024 * 1024 );
	if ( !WriteCacheText( report, "output\towner\thandler\tversion\tsource_digest\tfingerprint\tdecision\n" ) ) {
		return false;
	}
	int reused = 0;
	for ( int i = 0; i < ordered.Num( ); ++i ) {
		const int			   index	  = ordered[ i ];
		const conversionJob_t &job		  = graph.Job( index );
		const bool			   compatible = prior && ( *prior )[ index ] == keys[ index ];
		if ( compatible ) {
			++reused;
		}
		idStr row;
		sprintf( row, "%s\t%s\t%s\t%d\t%s\t%s\t%s\n", job.output.c_str( ), job.owner.c_str( ), job.handler.c_str( ),
				 HandlerVersion( job.handler ), job.sourceDigest.c_str( ), keys[ index ].c_str( ),
				 compatible ? "reuse" : "build" );
		if ( !WriteCacheText( report, row ) ) {
			return false;
		}
	}
	const idStr output = idStr( "reports/" ) + title + ( prior ? "_reuse.tsv" : "_keys.tsv" );
	if ( !PublishCacheFile( output, report ) ) {
		return false;
	}
	common->Printf( "jkxQ3Convert: cache %s jobs=%d reuse=%d build=%d owners=%d\n", title, graph.Count( ), reused,
					graph.Count( ) - reused, owners.GetNumKeyVals( ) );
	return true;
}

static bool ExportCache( const char *title, const char *base ) {
	if ( !ValidateMapList( ) ) {
		return false;
	}
	const idStr path = idStr( "reports/" ) + title + "_cache.cfg";
	idStrList	keys;
	if ( base ) {
		assetSet_t	  assets;
		sourcePlan_t  plan( assets, title );
		idFile_Memory record;
		return OpenSources( base, assets ) && plan.Build( NULL, "sp", false ) &&
			   Fingerprints( plan.Graph( ), plan.Order( ), keys ) &&
			   EncodeCache( title, plan.Graph( ), plan.Order( ), keys, record ) && PublishCacheFile( path, record ) &&
			   ReportCache( title, plan.Graph( ), plan.Order( ), keys, NULL );
	}
	idFileLocal file( fileSystem->OpenExplicitFileRead( fileSystem->RelativePathToOSPath( path, "fs_savepath" ) ) );
	if ( static_cast<idFile *>( file ) == NULL || file->Length( ) <= 0 || file->Length( ) > MAX_CACHE_BYTES ) {
		return false;
	}
	idList<char> data;
	data.SetNum( file->Length( ) );
	jobGraph_t	graph;
	idStrList	prior;
	idList<int> ordered;
	return file->Read( data.Ptr( ), data.Num( ) ) == data.Num( ) &&
		   DecodeCache( title, data.Ptr( ), data.Num( ), graph, prior ) && graph.Resolve( ordered ) &&
		   Fingerprints( graph, ordered, keys ) && ReportCache( title, graph, ordered, keys, &prior );
}
