// Copyright (C) 2026 JKX
// Group resolved product keys without depending on graph traversal order.
// The graph owns both strings throughout this sort.
struct ownerProduct_t {
	const char *owner;
	const char *output;
	int			index;
};

static int CompareOwnerProducts( const ownerProduct_t *a, const ownerProduct_t *b ) {
	const int order = idStr::Cmp( a->owner, b->owner );
	return order ? order : idStr::Cmp( a->output, b->output );
}

static bool OwnerDigest( const char *key ) {
	return key && idStr::Length( key ) == 64 && strspn( key, "0123456789abcdef" ) == 64;
}

static bool OwnerKeys( const jobGraph_t &graph, const idList<idStr> &keys, idDict &owners ) {
	owners.Clear( );
	if ( keys.Num( ) != graph.Count( ) ) {
		return false;
	}
	idList<ownerProduct_t> products;
	products.SetNum( graph.Count( ) );
	for ( int i = 0; i < graph.Count( ); ++i ) {
		const conversionJob_t &job = graph.Job( i );
		if ( job.owner.IsEmpty( ) || !OwnerDigest( keys[ i ] ) ) {
			return false;
		}
		products[ i ] = { job.owner.c_str( ), job.output.c_str( ), i };
	}
	if ( products.Num( ) > 1 ) {
		products.Sort( CompareOwnerProducts );
	}
	idDict result;
	for ( int first = 0; first < products.Num( ); ) {
		const char *owner = products[ first ].owner;
		if ( result.FindKey( owner ) ) {
			// Different spellings would alias in the case-insensitive manifest.
			return false;
		}
		int end = first + 1;
		while ( end < products.Num( ) && !idStr::Cmp( products[ end ].owner, owner ) ) {
			++end;
		}
		idCrypto::SHA256Stream stream;
		FingerprintText( stream, "jkx.owner.v1" );
		FingerprintText( stream, owner );
		FingerprintNumber( stream, end - first );
		for ( int i = first; i < end; ++i ) {
			const int index = products[ i ].index;
			FingerprintText( stream, graph.Job( index ).output );
			FingerprintText( stream, keys[ index ] );
		}
		result.Set( owner, FinishFingerprint( stream ) );
		first = end;
	}
	owners.TransferKeyValues( result );
	return true;
}

static bool ReuseOwner( const idDict &current, const char *owner, const char *priorKey, const char *priorFileDigest,
						idFile &pack ) {
	const idKeyValue *entry = owner && *owner ? current.FindKey( owner ) : NULL;
	if ( !entry || entry->GetKey( ) != owner || !OwnerDigest( priorKey ) || entry->GetValue( ) != priorKey ||
		 !OwnerDigest( priorFileDigest ) ) {
		return false;
	}
	int remaining = pack.Length( );
	if ( remaining <= 0 || pack.Seek( 0, FS_SEEK_SET ) != 0 ) {
		return false;
	}
	// Verify the published file independently of the compatible job plan.
	idCrypto::SHA256Stream stream;
	byte				   buffer[ 16384 ];
	while ( remaining > 0 ) {
		const int length = Min( remaining, int( sizeof( buffer ) ) );
		if ( pack.Read( buffer, length ) != length ) {
			return false;
		}
		stream.Update( buffer, length );
		remaining -= length;
	}
	return FinishFingerprint( stream ) == priorFileDigest;
}

static bool TestOwnerCache( ) {
	const char *names[] = { "jk2/textures/z.jpg", "jk2/scripts/test.ibi", "jk2/textures/a.jpg" };
	const char *images	= "assets_jk20";
	const char *scripts = "assets_jk23";
	idDict		baseline;
	for ( int pass = 0; pass < 3; ++pass ) {
		jobGraph_t graph;
		for ( int i = 0; i < 3; ++i ) {
			const int	index = pass ? 2 - i : i;
			const char *name  = names[ index ];
			char		digest[ 65 ];
			HashSourceBytes( reinterpret_cast<const byte *>( name ), idStr::Length( name ), digest );
			if ( !graph.Add( name, name + 4, index == 1 ? "icarus" : "jpeg", 0 ) ||
				 !graph.SetInputs( name, digest, pass == 2 && index == 1 ? "changed" : "", "",
								   index == 1 ? scripts : images ) ) {
				return false;
			}
		}
		idList<int> ordered;
		idStrList	keys;
		idDict		current;
		if ( !graph.Resolve( ordered ) || !Fingerprints( graph, ordered, keys ) || !OwnerKeys( graph, keys, current ) ||
			 current.GetNumKeyVals( ) != 2 ) {
			return false;
		}
		if ( !pass ) {
			baseline.TransferKeyValues( current );
		} else if ( idStr::Cmp( current.GetString( images ), baseline.GetString( images ) ) ||
					( !idStr::Cmp( current.GetString( scripts ), baseline.GetString( scripts ) ) ) != ( pass == 1 ) ) {
			return false;
		}
	}
	// A zero-member ZIP is a complete EOCD record. The second view has the
	// same length with a damaged signature, so a size-only check cannot pass.
	const char	  zip[ 22 ]		= { 'P', 'K', 5, 6 };
	const char	  damaged[ 22 ] = { 'X', 'K', 5, 6 };
	idFile_Memory pack( "images.pk4", zip, sizeof( zip ) );
	idFile_Memory corrupt( "images.pk4", damaged, sizeof( damaged ) );
	char		  digest[ 65 ];
	HashSourceBytes( reinterpret_cast<const byte *>( zip ), sizeof( zip ), digest );
	const char *key = baseline.GetString( images );
	return !pack.Seek( 8, FS_SEEK_SET ) && ReuseOwner( baseline, images, key, digest, pack ) &&
		   !ReuseOwner( baseline, scripts, key, digest, pack ) && !ReuseOwner( baseline, images, key, digest, corrupt );
}
