// The converter fixture publishes into an isolated product directory.
// Keep ownership keys separate from checksums of the actual ZIP bytes.
struct productIndex_t {
	idDict keys;
	idDict hashes;
	idDict consumers;
	idStr  cfgHash;
	idStr  sumsHash;

	static int Allowed( const idStr &leaf ) {
		if ( leaf == "assets_jkx0.pk4" || leaf == "assets_jkx3.pk4" ) {
			return 3;
		}
		if ( !PublicationLeaf( leaf ) ) {
			return 0;
		}
		if ( !leaf.Cmpn( "assets_jk2", 10 ) || leaf == "maps_jk2.pk4" || !leaf.Cmpn( "maps_jk2_", 9 ) ) {
			return 1;
		}
		if ( !leaf.Cmpn( "assets_jk3", 10 ) || leaf == "maps_jk3.pk4" || !leaf.Cmpn( "maps_jk3_", 9 ) ) {
			return 2;
		}
		return 0;
	}

	void Encode( idStr &cfg, idStr &sums ) const {
		idStrList leaves;
		for ( int i = 0; i < keys.GetNumKeyVals( ); ++i ) {
			leaves.Append( keys.GetKeyVal( i )->GetKey( ) );
		}
		leaves.Sort( );
		cfg = "jkxMedia 2\n";
		sums.Clear( );
		for ( int i = 0; i < leaves.Num( ); ++i ) {
			const idStr &leaf = leaves[ i ];
			cfg += "pack \"" + leaf + "\" \"" + keys.GetString( leaf ) + "\" \"" + consumers.GetString( leaf ) + "\"\n";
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
			 !lexer.ExpectTokenString( "2" ) ) {
			return false;
		}
		idToken token;
		while ( lexer.ReadToken( &token ) ) {
			idToken leaf;
			idToken key;
			idToken mask;
			idStr	hash;
			if ( token != "pack" || !CachedField( lexer, leaf ) || !PublicationLeaf( leaf ) ||
				 !leaf.CheckExtension( "pk4" ) || keys.FindKey( leaf ) || !CachedField( lexer, key ) ||
				 !CacheHex( key ) || !CachedField( lexer, mask ) || mask.Length( ) != 1 || mask[ 0 ] < '1' ||
				 mask[ 0 ] > '3' || ( ( mask[ 0 ] - '0' ) & ~Allowed( leaf ) ) ||
				 !PublicationHash( ProductOSPath( leaf ), hash ) || !CacheHex( hash ) ) {
				return false;
			}
			keys.Set( leaf, key );
			consumers.Set( leaf, mask );
			hashes.Set( leaf, hash );
		}
		// Recreate both records from the validated names and the files on
		// disk. Reject stale entries, duplicate names and edits in either title.
		idStr cfg;
		idStr sums;
		Encode( cfg, sums );
		char cfgDigest[ 65 ];
		HashSourceBytes( reinterpret_cast<const byte *>( text ), file->Length( ), cfgDigest );
		cfgHash = cfgDigest;
		char  expected[ 65 ];
		HashSourceBytes( reinterpret_cast<const byte *>( sums.c_str( ) ), sums.Length( ), expected );
		return keys.GetNumKeyVals( ) && !lexer.HadError( ) && cfg.Length( ) == file->Length( ) && cfg == text &&
			   PublicationHash( checksum, sumsHash ) && sumsHash == expected;
	}
};

// Only a complete installation can replace the existing campaign. A
// standalone export may refresh its own scenes but cannot shadow an
// installed title, including one still using the old per-map layout.
static bool StageMapLayout( publication_t &transaction, productIndex_t &index, const char *title, bool install ) {
	if ( !title || ( idStr::Cmp( title, "jk2" ) && idStr::Cmp( title, "jk3" ) ) ) {
		return false;
	}
	const idStr combined = idStr( "maps_" ) + title + ".pk4";
	const int	consumer = productIndex_t::Allowed( combined );
	if ( !index.keys.FindKey( combined ) &&
		 openq4::DurableStatusExact( ProductOSPath( combined ) ) != openq4::DurableReadResult::Missing ) {
		common->Warning( "jkxQ3Convert: unowned map pack %s", combined.c_str( ) );
		return false;
	}
	if ( !install ) {
		if ( index.keys.FindKey( combined ) || ( index.consumers.GetInt( "assets_jkx3.pk4" ) & consumer ) ) {
			common->Warning( "jkxQ3Convert: standalone export would conflict with installed %s maps", title );
			return false;
		}
		return true;
	}
	// Retire exactly the SP scenes being replaced, including derived maps.
	// Journal their verified prior bytes with the new pack and both records.
	for ( int i = 0; i < MapCount( ); ++i ) {
		const mapEntry_t &map = MapEntry( i );
		if ( idStr::Cmpn( map.id, title, 3 ) || !FindMap( map.id, "sp", false ) ) {
			continue;
		}
		const idStr leaf = idStr( "maps_" ) + title + "_" + ( map.id + 4 ) + ".pk4";
		if ( !index.keys.FindKey( leaf ) ) {
			if ( openq4::DurableStatusExact( ProductOSPath( leaf ) ) != openq4::DurableReadResult::Missing ) {
				common->Warning( "jkxQ3Convert: unowned map pack %s", leaf.c_str( ) );
				return false;
			}
			continue;
		}
		if ( index.consumers.GetInt( leaf ) != consumer ||
			 !transaction.Remove( leaf, index.hashes.GetString( leaf ) ) ) {
			return false;
		}
		index.keys.Delete( leaf );
		index.hashes.Delete( leaf );
		index.consumers.Delete( leaf );
	}
	return true;
}

static bool StageRecord( publication_t &transaction, const char *leaf, const idStr &text ) {
	char digest[ 65 ];
	HashSourceBytes( reinterpret_cast<const byte *>( text.c_str( ) ), text.Length( ), digest );
	return transaction.Reserve( leaf ) &&
		   openq4::DurableCreateExact( ProductOSPath( idStr( leaf ) + ".pending" ), text.c_str( ), text.Length( ) ) &&
		   transaction.Add( leaf, digest );
}

static bool CommitProducts( publication_t &transaction, const productIndex_t &index ) {
	if ( !index.keys.GetNumKeyVals( ) ) {
		return transaction.Remove( "installation.cfg", index.cfgHash ) &&
			   transaction.Remove( "installation.sha256", index.sumsHash ) && transaction.Commit( );
	}
	idStr cfg;
	idStr sums;
	index.Encode( cfg, sums );
	return StageRecord( transaction, "installation.cfg", cfg ) &&
		   StageRecord( transaction, "installation.sha256", sums ) && transaction.Commit( );
}

static bool StageMedia( publication_t &transaction, productIndex_t &index, const char *title, assetSet_t &assets,
						const jobGraph_t &graph, idList<productMember_t> &members, const idStrList &keys,
						mediaProgress_t &progress, int &changed ) {
	const int consumer = !idStr::Cmp( title, "jk2" ) ? 1 : 2;
	idDict	  wanted;
	changed = 0;
	for ( int first = 0; first < members.Num( ); ) {
		const idStr			  &owner = members[ first ].owner;
		const idStr			   leaf	 = owner + ".pk4";
		int					   end	 = first;
		idCrypto::SHA256Stream stream;
		FingerprintText( stream, "jkx.media.zip.v1" );
		FingerprintText( stream, owner );
		while ( end < members.Num( ) && members[ end ].owner == owner ) {
			FingerprintText( stream, keys[ members[ end ].index ] );
			FingerprintText( stream, members[ end ].path );
			FingerprintText( stream, members[ end ].compress ? "deflate" : "store" );
			++end;
		}
		const idStr key = FinishFingerprint( stream );
		wanted.Set( leaf, "1" );
		const int prior = index.consumers.GetInt( leaf );
		if ( !( prior & consumer ) ) {
			index.consumers.SetInt( leaf, prior | consumer );
			++changed;
		}
		if ( key != index.keys.GetString( leaf ) ) {
			if ( prior & ~consumer ) {
				common->Warning( "jkxQ3Convert: different shared inputs for %s, preserving the other installation",
								 leaf.c_str( ) );
				return false;
			}
			idStr hash;
			if ( ( !index.keys.FindKey( leaf ) &&
				   openq4::DurableStatusExact( ProductOSPath( leaf ) ) != openq4::DurableReadResult::Missing ) ||
				 !transaction.Reserve( leaf ) || !EmitMedia( progress, assets, graph, members, first, end, leaf ) ||
				 !VerifyProducts( leaf, members, first, end, hash ) || !transaction.Add( leaf, hash ) ) {
				common->Warning( "jkxQ3Convert: cannot publish %s", leaf.c_str( ) );
				return false;
			}
			index.keys.Set( leaf, key );
			index.hashes.Set( leaf, hash );
			++changed;
		} else {
			progress.Advance( end, members.Num( ), 0, leaf );
		}
		first = end;
	}
	// Retire obsolete volumes when input shrinks. Removing a title is
	// the same operation with an empty set of requested packages.
	for ( int i = index.keys.GetNumKeyVals( ) - 1; i >= 0; --i ) {
		const idStr leaf  = index.keys.GetKeyVal( i )->GetKey( );
		const int	prior = index.consumers.GetInt( leaf );
		const bool	campaign = !leaf.Cmpn( "maps_", 5 ) || leaf == "assets_jk21.pk4" || leaf == "assets_jk31.pk4" ||
							   leaf == "assets_jk33.pk4" || leaf == "assets_jk23.pk4" || leaf == "assets_jkx3.pk4";
		if ( wanted.FindKey( leaf ) || !( prior & consumer ) || ( members.Num( ) && campaign ) ) {
			continue;
		}
		++changed;
		if ( prior & ~consumer ) {
			index.consumers.SetInt( leaf, prior & ~consumer );
		} else {
			if ( !transaction.Remove( leaf, index.hashes.GetString( leaf ) ) ) {
				return false;
			}
			index.keys.Delete( leaf );
			index.hashes.Delete( leaf );
			index.consumers.Delete( leaf );
		}
	}
	return true;
}

static bool PublishMedia( publication_t &transaction, const char *title, assetSet_t &assets, const jobGraph_t &graph,
						  idList<productMember_t> &members, const idStrList &keys, mediaProgress_t &progress ) {
	productIndex_t index;
	if ( !index.Load( ) ) {
		common->Warning( "jkxQ3Convert: invalid media records or modified package, preserving existing files" );
		return false;
	}
	int changed;
	return StageMedia( transaction, index, title, assets, graph, members, keys, progress, changed ) &&
		   ( !changed || CommitProducts( transaction, index ) );
}

static bool ExportMedia( const char *title, const char *base, bool packed ) {
	assetSet_t				assets;
	sourcePlan_t			plan( assets, title );
	idList<productMember_t> members;
	mediaProgress_t			progress;
	if ( base && ( !OpenSources( base, assets ) || !plan.BuildMedia( ) || !PlanMediaMembers( plan, members ) ) ) {
		common->Warning( "jkxQ3Convert: cannot plan media for %s (%s)", title, plan.Error( ) );
		return false;
	}
	if ( !packed ) {
		return EmitMedia( progress, assets, plan.Graph( ), members, 0, members.Num( ), NULL );
	}
	idStrList keys;
	if ( base && !Fingerprints( plan.Graph( ), plan.Order( ), keys ) ) {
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
		if ( PublishMedia( transaction, title, assets, plan.Graph( ), members, keys, progress ) ) {
			return true;
		}
		if ( *transaction.Error( ) ) {
			common->Warning( "jkxQ3Convert: media transaction failed (%s)", transaction.Error( ) );
		}
	}
	if ( !RecoverPublication( dir ) ) {
		common->Warning( "jkxQ3Convert: pending media recovery requires attention" );
	}
	return false;
}
