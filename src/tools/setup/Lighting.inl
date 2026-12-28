// Copyright (C) 2026 JKX
// Included inside jkxSetup. Optional lighting stays outside the mounted game.
namespace {
bool GridDigestMatches( const byte *digest, const idStr &expected ) {
	static const char digits[] = "0123456789abcdef";
	if ( expected.Length( ) != 2 * idCrypto::SHA256_DIGEST_BYTES ) {
		return false;
	}
	for ( int i = 0; i < static_cast<int>( idCrypto::SHA256_DIGEST_BYTES ); ++i ) {
		if ( expected[ 2 * i ] != digits[ digest[ i ] >> 4 ] || expected[ 2 * i + 1 ] != digits[ digest[ i ] & 15 ] ) {
			return false;
		}
	}
	return true;
}

bool GridMapDigest( const char *path, byte *digest ) {
	idFile	   *source = fileSystem->OpenFileRead( path, false );
	idFileLocal file( source );
	if ( !source || source->Length( ) <= 0 ) {
		return false;
	}
	idCrypto::SHA256Stream hash;
	byte				   block[ 32768 ];
	for ( int remaining = source->Length( ); remaining > 0; ) {
		const int size = Min( remaining, static_cast<int>( sizeof( block ) ) );
		if ( source->Read( block, size ) != size ) {
			return false;
		}
		hash.Update( block, size );
		remaining -= size;
	}
	hash.Final( digest );
	return true;
}

struct Lighting {
	idStr		 hash;
	idList<byte> bytes;
};

bool ReadGrid( const char *map, Lighting &grid ) {
	idStr path = Sys_EXEPath( );
	path.StripFilename( );
	path.AppendPath( "lighting/grids.pk4" );
	q3converter::archiveView_t archive;
	{
		idFile	   *source = fileSystem->OpenExplicitFileRead( path );
		idFileLocal file( source );
		if ( !source ) {
			SDL_PathInfo info;
			return !SDL_GetPathInfo( path, &info );
		}
		if ( !archive.Open( path, source->Length( ) ) || archive.DuplicateCount( ) ) {
			return false;
		}
	}
	idList<byte> index;
	if ( !archive.Read( archive.Find( "index.cfg" ), index, 65536 ) || !index.Num( ) ||
		 memchr( index.Ptr( ), 0, index.Num( ) ) ) {
		return false;
	}
	index.Append( 0 );
	idLexer lexer( reinterpret_cast<const char *>( index.Ptr( ) ), index.Num( ) - 1, "lighting/index.cfg",
				   LEXFL_NOERRORS | LEXFL_NOWARNINGS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS );
	idToken token;
	idStr	mapHash;
	idStr	packHash;
	idStr	member;
	idStrList rows;
	while ( lexer.ReadToken( &token ) ) {
		idToken name;
		idToken scene;
		idToken pack;
		idToken key;
		if ( token != "grid" || !lexer.ReadTokenOnLine( &name ) || !lexer.ReadTokenOnLine( &scene ) ||
			 !lexer.ReadTokenOnLine( &pack ) || !lexer.ReadTokenOnLine( &key ) || scene.Length( ) != 64 ||
			 pack.Length( ) != 64 || key != "maps/" + name + ".lightgridpack" || name.Find( ".." ) >= 0 ||
			 name.Find( ':' ) >= 0 || name.Find( '\\' ) >= 0 || archive.Find( key ) < 0 ) {
			return false;
		}
		if ( rows.FindIndex( name ) >= 0 || strspn( scene, "0123456789abcdef" ) != 64 ||
			 strspn( pack, "0123456789abcdef" ) != 64 ) {
			return false;
		}
		rows.Append( name );
		if ( name == map ) {
			mapHash	 = scene;
			packHash = pack;
			member	 = key;
		}
	}
	if ( lexer.HadError( ) || rows.Num( ) + 1 != archive.Count( ) ) {
		return false;
	}
	if ( member.IsEmpty( ) ) {
		return true;
	}
	const idStr scene = va( "maps/%s.map", map );
	byte digest[ idCrypto::SHA256_DIGEST_BYTES ];
	if ( !GridMapDigest( scene, digest ) ) {
		return false;
	}
	if ( !GridDigestMatches( digest, mapHash ) ) {
		common->Printf( "Skipping lighting for %s because the converted map changed\n", map );
		return true;
	}
	idList<byte> &bytes = grid.bytes;
	if ( !archive.Read( archive.Find( member ), bytes, 256u * 1024u * 1024u ) || bytes.Num( ) <= 20 ||
		 memcmp( bytes.Ptr( ), "LGPK\x02\0\0\0", 8 ) ) {
		return false;
	}
	idCrypto::SHA256( bytes.Ptr( ), bytes.Num( ), digest );
	if ( !GridDigestMatches( digest, packHash ) ) {
		return false;
	}
	grid.hash = packHash;
	return true;
}

bool InstallGrid( const Lighting &grid, const idStr &destination ) {
	const idList<byte> &bytes  = grid.bytes;
	idFile	   *output = fileSystem->OpenExplicitFileWrite( destination );
	idFileLocal file( output );
	return output && output->Write( bytes.Ptr( ), bytes.Num( ) ) == bytes.Num( ) && output->Sync( );
}
} // namespace
