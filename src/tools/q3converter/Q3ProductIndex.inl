// The converter fixture publishes into an isolated product directory.
// Keep ownership keys separate from checksums of the actual ZIP bytes.
struct productIndex_t {
	idDict keys;
	idDict hashes;

	void Encode( idStr &cfg, idStr &sums ) const {
		idStrList leaves;
		for ( int i = 0; i < keys.GetNumKeyVals( ); ++i ) {
			leaves.Append( keys.GetKeyVal( i )->GetKey( ) );
		}
		leaves.Sort( );
		cfg = "jkxMedia 1\n";
		sums.Clear( );
		for ( int i = 0; i < leaves.Num( ); ++i ) {
			const idStr &leaf = leaves[ i ];
			cfg += "pack \"" + leaf + "\" \"" + keys.GetString( leaf ) + "\"\n";
			sums += idStr( hashes.GetString( leaf ) ) + "  " + leaf + "\n";
		}
	}

	bool Load( ) {
		const idStr path	 = ProductOSPath( "installation.cfg" );
		const idStr checksum = ProductOSPath( "installation.sha256" );
		if ( openq4::DurableStatusExact( path ) == openq4::DurableReadResult::Missing ) {
			return openq4::DurableStatusExact( checksum ) == openq4::DurableReadResult::Missing;
		}
		idFileLocal file( fileSystem->OpenExplicitFileRead( path ) );
		char		text[ 8192 ];
		if ( !static_cast<idFile *>( file ) || file->Length( ) <= 0 || file->Length( ) >= int( sizeof( text ) ) ||
			 file->Read( text, file->Length( ) ) != file->Length( ) ) {
			return false;
		}
		text[ file->Length( ) ] = 0;
		idLexer lexer( LEXFL_NOFATALERRORS | LEXFL_NOSTRINGESCAPECHARS | LEXFL_NOSTRINGCONCAT );
		if ( !lexer.LoadMemory( text, file->Length( ), "JKX media index" ) || !lexer.ExpectTokenString( "jkxMedia" ) ||
			 !lexer.ExpectTokenString( "1" ) ) {
			return false;
		}
		idToken token;
		while ( lexer.ReadToken( &token ) ) {
			idToken leaf;
			idToken key;
			idStr	hash;
			if ( token != "pack" || !CachedField( lexer, leaf ) || !PublicationLeaf( leaf ) ||
				 !leaf.CheckExtension( "pk4" ) || keys.FindKey( leaf ) || !CachedField( lexer, key ) ||
				 !CacheHex( key ) || !PublicationHash( ProductOSPath( leaf ), hash ) || !CacheHex( hash ) ) {
				return false;
			}
			keys.Set( leaf, key );
			hashes.Set( leaf, hash );
		}
		// Recreate both records from the validated names and the files on
		// disk. Reject stale entries, duplicate names and edits in either title.
		idStr cfg;
		idStr sums;
		Encode( cfg, sums );
		idStr actual;
		char  expected[ 65 ];
		HashSourceBytes( reinterpret_cast<const byte *>( sums.c_str( ) ), sums.Length( ), expected );
		return keys.GetNumKeyVals( ) && !lexer.HadError( ) && cfg.Length( ) == file->Length( ) && cfg == text &&
			   PublicationHash( checksum, actual ) && actual == expected;
	}
};

static bool StageRecord( publication_t &transaction, const char *leaf, const idStr &text ) {
	char digest[ 65 ];
	HashSourceBytes( reinterpret_cast<const byte *>( text.c_str( ) ), text.Length( ), digest );
	return transaction.Reserve( leaf ) &&
		   openq4::DurableCreateExact( ProductOSPath( idStr( leaf ) + ".pending" ), text.c_str( ), text.Length( ) ) &&
		   transaction.Add( leaf, digest );
}

static bool PublishMedia( publication_t &transaction, assetSet_t &assets, const jobGraph_t &graph,
						  idList<productMember_t> &members, const idDict &owners ) {
	productIndex_t index;
	if ( !index.Load( ) ) {
		common->Warning( "jkxQ3Convert: invalid media records or modified package, preserving existing files" );
		return false;
	}
	int changed = 0;
	for ( int first = 0; first < members.Num( ); ) {
		const idStr			  &owner = members[ first ].owner;
		const idStr			   leaf	 = owner + ".pk4";
		int					   end	 = first;
		idCrypto::SHA256Stream stream;
		FingerprintText( stream, "jkx.media.zip.v1" );
		FingerprintText( stream, owners.GetString( owner ) );
		while ( end < members.Num( ) && members[ end ].owner == owner ) {
			FingerprintText( stream, members[ end ].path );
			FingerprintText( stream, members[ end ].compress ? "deflate" : "store" );
			++end;
		}
		const idStr key = FinishFingerprint( stream );
		if ( key != index.keys.GetString( leaf ) ) {
			idStr hash;
			if ( ( !index.keys.FindKey( leaf ) &&
				   openq4::DurableStatusExact( ProductOSPath( leaf ) ) != openq4::DurableReadResult::Missing ) ||
				 !transaction.Reserve( leaf ) || !EmitMedia( assets, graph, members, first, end, leaf ) ||
				 !VerifyProducts( leaf, members, first, end, hash ) || !transaction.Add( leaf, hash ) ) {
				common->Warning( "jkxQ3Convert: cannot publish %s", leaf.c_str( ) );
				return false;
			}
			index.keys.Set( leaf, key );
			index.hashes.Set( leaf, hash );
			++changed;
		}
		first = end;
	}
	if ( !changed ) {
		return true;
	}
	idStr cfg;
	idStr sums;
	index.Encode( cfg, sums );
	return StageRecord( transaction, "installation.cfg", cfg ) &&
		   StageRecord( transaction, "installation.sha256", sums ) && transaction.Commit( );
}

static bool ExportMedia( const char *title, const char *base, bool packed ) {
	assetSet_t				assets;
	sourcePlan_t			plan( assets, title );
	idList<productMember_t> members;
	if ( !OpenSources( base, assets ) || !plan.BuildMedia( ) || !PlanMediaMembers( plan.Graph( ), members ) ) {
		common->Warning( "jkxQ3Convert: cannot plan media for %s (%s)", title, plan.Error( ) );
		return false;
	}
	if ( !packed ) {
		return EmitMedia( assets, plan.Graph( ), members, 0, members.Num( ), NULL );
	}
	idStrList keys;
	idDict	  owners;
	if ( !Fingerprints( plan.Graph( ), plan.Order( ), keys ) || !OwnerKeys( plan.Graph( ), keys, owners ) ) {
		return false;
	}
	idStr dir = ProductOSPath( "jkx-publish.lock" );
	fileSystem->CreateOSPath( dir );
	dir.StripFilename( );
	{
		publication_t transaction;
		if ( !transaction.Begin( dir ) ) {
			common->Warning( "jkxQ3Convert: %s", transaction.Error( ) );
			return false;
		}
		if ( PublishMedia( transaction, assets, plan.Graph( ), members, owners ) ) {
			return true;
		}
		common->Warning( "jkxQ3Convert: media transaction failed (%s)", transaction.Error( ) );
	}
	if ( !RecoverPublication( dir ) ) {
		common->Warning( "jkxQ3Convert: pending media recovery requires attention" );
	}
	return false;
}
