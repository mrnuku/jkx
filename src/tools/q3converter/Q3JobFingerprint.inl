// Copyright (C) 2026 JKX
// Fingerprint format v1 uses little-endian 32-bit integers and byte-counted
// strings. No native object representation, timestamps or job indices enter
// the cache key. Change the domain tag if the field layout changes.
static void FingerprintNumber( idCrypto::SHA256Stream &stream, uint32_t value ) {
	const byte data[] = { byte( value ), byte( value >> 8 ), byte( value >> 16 ), byte( value >> 24 ) };
	stream.Update( data, sizeof( data ) );
}

static void FingerprintText( idCrypto::SHA256Stream &stream, const idStr &text ) {
	FingerprintNumber( stream, uint32_t( text.Length( ) ) );
	stream.Update( text.c_str( ), size_t( text.Length( ) ) );
}

static idStr FinishFingerprint( idCrypto::SHA256Stream &stream ) {
	byte digest[ idCrypto::SHA256_DIGEST_BYTES ];
	stream.Final( digest );
	const char *hex = "0123456789abcdef";
	char		key[ 2 * idCrypto::SHA256_DIGEST_BYTES + 1 ];
	for ( int j = 0; j < int( sizeof( digest ) ); ++j ) {
		key[ 2 * j ]	 = hex[ digest[ j ] >> 4 ];
		key[ 2 * j + 1 ] = hex[ digest[ j ] & 15 ];
	}
	key[ sizeof( key ) - 1 ] = '\0';
	return key;
}

struct fingerprintDependency_t {
	const char *output;
	int			index;
};

static int CompareFingerprintDependencies( const fingerprintDependency_t *a, const fingerprintDependency_t *b ) {
	return idStr::Cmp( a->output, b->output );
}

typedef int ( *fingerprintVersionFn_t )( const char *handler );

static bool ComputeJobFingerprints( const jobGraph_t &graph, const idList<int> &ordered, idList<idStr> &keys,
									fingerprintVersionFn_t versionFor ) {
	keys.Clear( );
	if ( ordered.Num( ) != graph.Count( ) ) {
		return false;
	}
	idList<idStr> result;
	result.SetNum( graph.Count( ) );
	idList<fingerprintDependency_t> dependencies;
	for ( int i = 0; i < ordered.Num( ); ++i ) {
		const int index = ordered[ i ];
		if ( index < 0 || index >= graph.Count( ) || !result[ index ].IsEmpty( ) ) {
			return false;
		}
		const conversionJob_t &job	   = graph.Job( index );
		const int			   version = versionFor( job.handler );
		if ( version <= 0 || job.sourceDigest.IsEmpty( ) || job.owner.IsEmpty( ) ) {
			return false;
		}
		idCrypto::SHA256Stream stream;
		FingerprintText( stream, "jkx.job.v1" );
		FingerprintText( stream, job.output );
		FingerprintText( stream, job.source );
		FingerprintText( stream, job.sourceDigest );
		FingerprintText( stream, job.manifest );
		FingerprintText( stream, job.owner );
		FingerprintText( stream, job.settings );
		FingerprintText( stream, job.handler );
		FingerprintNumber( stream, job.tier );
		FingerprintNumber( stream, version );
		FingerprintNumber( stream, job.dependencies.Num( ) );

		// Edges are a set. Hash each producer's declared output spelling
		// once, independent of discovery order and lookup aliases.
		dependencies.SetNum( 0, false );
		for ( int j = 0; j < job.dependencies.Num( ); ++j ) {
			const int required = graph.Find( job.dependencies[ j ] );
			if ( required < 0 || result[ required ].IsEmpty( ) || graph.Job( required ).tier > job.tier ) {
				return false;
			}
			dependencies.Append( fingerprintDependency_t{ graph.Job( required ).output.c_str( ), required } );
		}
		if ( dependencies.Num( ) > 1 ) {
			dependencies.Sort( CompareFingerprintDependencies );
		}
		for ( int j = 0; j < dependencies.Num( ); ++j ) {
			const int required = dependencies[ j ].index;
			FingerprintText( stream, graph.Job( required ).output );
			FingerprintText( stream, result[ required ] );
		}
		result[ index ] = FinishFingerprint( stream );
	}
	keys.Swap( result );
	return true;
}

static bool Fingerprints( const jobGraph_t &graph, const idList<int> &ordered, idList<idStr> &keys ) {
	return ComputeJobFingerprints( graph, ordered, keys, HandlerVersion );
}

static int FingerprintTestVersion( const char * ) {
	return 1;
}

static int FingerprintTestUpgrade( const char *handler ) {
	return !idStr::Cmp( handler, "jpeg" ) ? 2 : 1;
}

static bool TestFingerprints( ) {
	const char *digest	 = "1111111111111111111111111111111111111111111111111111111111111111";
	const char *image	 = "textures/a.tga";
	const char *material = "materials/a.mtr";
	const char *other	 = "textures/b.tga";
	jobGraph_t	graph;
	idList<int> ordered;
	idStrList	baseline;
	if ( !graph.Add( material, "a.shader", "material_stages", 1 ) || !graph.Add( image, "images/a.jpg", "jpeg", 0 ) ||
		 !graph.Add( other, "images/b.tga", "pbr", 0 ) || !graph.Require( material, other ) ||
		 !graph.Require( material, "TEXTURES/A.TGA" ) || !graph.Resolve( ordered ) ||
		 Fingerprints( graph, ordered, baseline ) || graph.SetInputs( image, "invalid", "rgb", "shared-v1", "jk2" ) ||
		 !graph.SetInputs( image, digest, "rgb", "shared-v1", "jk2" ) ||
		 !graph.SetInputs( other, digest, "rgba", "shared-v1", "jk3" ) ||
		 !graph.SetInputs( material, digest, "", "shared-v1", "jk2" ) ||
		 !ComputeJobFingerprints( graph, ordered, baseline, FingerprintTestVersion ) ||
		 baseline[ 1 ] != "44b90fc87862b6043d2a10ddfc9b9161954298e700fe10bc482e21c34d608003" ) {
		return false;
	}
	idStrList keys;
	if ( !Fingerprints( graph, ordered, keys ) ||
		 !ComputeJobFingerprints( graph, ordered, keys, FingerprintTestUpgrade ) || keys[ 1 ] == baseline[ 1 ] ||
		 keys[ 0 ] == baseline[ 0 ] || keys[ 2 ] != baseline[ 2 ] ) {
		return false;
	}
	// Shuffling jobs and edges changes indices but preserves physical inputs.
	jobGraph_t reordered;
	if ( !reordered.Add( other, "images/b.tga", "pbr", 0 ) || !reordered.Add( image, "images/a.jpg", "jpeg", 0 ) ||
		 !reordered.Add( material, "a.shader", "material_stages", 1 ) || !reordered.Require( material, image ) ||
		 !reordered.Require( material, other ) || !reordered.SetInputs( image, digest, "rgb", "shared-v1", "jk2" ) ||
		 !reordered.SetInputs( other, digest, "rgba", "shared-v1", "jk3" ) ||
		 !reordered.SetInputs( material, digest, "", "shared-v1", "jk2" ) || !reordered.Resolve( ordered ) ||
		 !ComputeJobFingerprints( reordered, ordered, keys, FingerprintTestVersion ) || keys[ 0 ] != baseline[ 2 ] ||
		 keys[ 1 ] != baseline[ 1 ] || keys[ 2 ] != baseline[ 0 ] ) {
		return false;
	}
	const char *changes[][ 4 ] = {
		{ digest, "rgba", "shared-v1", "jk2" },
		{ digest, "rgb", "shared-v2", "jk2" },
		{ digest, "rgb", "shared-v1", "jk3" },
		{ "2111111111111111111111111111111111111111111111111111111111111111", "rgb", "shared-v1", "jk2" } };
	if ( !graph.Resolve( ordered ) ) {
		return false;
	}
	for ( const char *const( &change )[ 4 ] : changes ) {
		if ( !graph.SetInputs( image, change[ 0 ], change[ 1 ], change[ 2 ], change[ 3 ] ) ||
			 !ComputeJobFingerprints( graph, ordered, keys, FingerprintTestVersion ) || keys[ 1 ] == baseline[ 1 ] ||
			 keys[ 0 ] == baseline[ 0 ] || keys[ 2 ] != baseline[ 2 ] ) {
			return false;
		}
	}
	ordered[ 0 ] = 0;
	if ( Fingerprints( graph, ordered, keys ) || keys.Num( ) ) {
		return false;
	}
	jobGraph_t unknown;
	return unknown.Add( image, "images/a.jpg", "unsupported_job", 0 ) &&
		   unknown.SetInputs( image, digest, "rgb", "shared-v1", "jk2" ) && unknown.Resolve( ordered ) &&
		   !Fingerprints( unknown, ordered, keys ) && !keys.Num( );
}
