static int CompareArchiveNames( const idStr *a, const idStr *b ) {
	const int order = idStr::Icmp( a->c_str( ), b->c_str( ) );
	return order != 0 ? order : idStr::Cmp( a->c_str( ), b->c_str( ) );
}

static bool OpenSources( const char *base, assetSet_t &assets,
						 const bspSettings_t &limits = ConversionContext( ).limits ) {
	conversionContext_t &context = ConversionContext( );
	idStrList			&files	 = context.archiveNames;
	if ( files.Num( ) == 0 || context.sourceRoot.Cmp( base ) != 0 ) {
		files.Clear( );
		if ( Sys_ListFiles( base, ".pk3", files ) <= 0 || files.Num( ) > 32 ) {
			files.Clear( );
			common->Warning( "jkxQ3Convert: expected 1-32 source PK3 archives in %s", base );
			return false;
		}
		files.Sort( CompareArchiveNames );
		context.sourceRoot = base;
	}
	for ( int i = 0; i < files.Num( ); ++i ) {
		if ( i != 0 && idStr::Icmp( files[ i ], files[ i - 1 ] ) == 0 ) {
			common->Warning( "jkxQ3Convert: case-colliding source archive names" );
			return false;
		}
		const idStr path = idStr( base ) + "/" + files[ i ];
		idFileLocal file( fileSystem->OpenExplicitFileRead( path ) );
		if ( static_cast<idFile *>( file ) == NULL || !assets.Add( path, file->Length( ), limits ) ) {
			common->Warning( "jkxQ3Convert: source archive failed: %s (error %d)", path.c_str( ),
							 int( assets.Diagnostic( ).error ) );
			return false;
		}
	}
	return true;
}

#include "Q3Inventory.inl"

static void HashSourceBytes( const unsigned char *bytes, size_t length, char hash[ 65 ] ) {
	unsigned char digest[ 32 ];
	idCrypto::SHA256( bytes, length, digest );
	const char *hex = "0123456789abcdef";
	for ( int i = 0; i < 32; ++i ) {
		hash[ i * 2 ]	  = hex[ digest[ i ] >> 4 ];
		hash[ i * 2 + 1 ] = hex[ digest[ i ] & 15 ];
	}
	hash[ 64 ] = '\0';
}

static void HashSourceBytes( const idList<unsigned char> &bytes, char hash[ 65 ] ) {
	HashSourceBytes( bytes.Ptr( ), bytes.Num( ), hash );
}

struct sharedAsset_t {
	const char *path;
	const char *hash;
	const char *kind;
	int			length;
};

static const sharedAsset_t sharedAssets[] = {
#include "SharedAssets.inc"
};

// A material keeps its title-specific definition even when the input image is common.
static bool SharedSource( const char *name, const idList<unsigned char> &bytes, const char *kind, idStr &output ) {
	if ( idStr::Cmp( outputNamespace.assets, outputNamespace.academy ? "jk3" : "jk2" ) != 0 ) {
		return false;
	}
	idStr path = name;
	path.BackSlashesToSlashes( );
	path.ToLower( );
	int first = 0;
	int last  = sizeof( sharedAssets ) / sizeof( sharedAssets[ 0 ] );
	while ( first < last ) {
		const int			 mid   = ( first + last ) / 2;
		const sharedAsset_t &entry = sharedAssets[ mid ];
		const int			 order = strcmp( path.c_str( ), entry.path );
		if ( order < 0 ) {
			last = mid;
		} else if ( order > 0 ) {
			first = mid + 1;
		} else {
			if ( strcmp( entry.kind, kind ) != 0 ) {
				return false;
			}
			char hash[ 65 ];
			HashSourceBytes( bytes, hash );
			if ( entry.length != bytes.Num( ) || strcmp( hash, entry.hash ) != 0 ) {
				common->Warning( "jkxQ3Convert: modified source %s stays title-local", name );
				return false;
			}
			output = "textures/jkx/";
			output += path.Icmpn( "textures/", 9 ) == 0 ? entry.path + 9 : entry.path;
			return true;
		}
	}
	return false;
}
