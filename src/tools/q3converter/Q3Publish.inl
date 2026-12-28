// Copyright (C) 2026 JKX
// All writers and recovery take the same permanent OS lease. The journal
// claims only absent pending names until every staged digest is verified.
// A sealed journal records both generations before the first rename.
// "-" in a sealed record means absence in that generation. A removal
// has a verified old hash and no new bytes or pending-file ownership.
static bool PublicationLeaf( const char *leaf ) {
	if ( !leaf ) {
		return false;
	}
	const char *fixed[] = { "installation.cfg", "installation.sha256", "assets_jkx0.pk4", "assets_jk20.pk4",
							"assets_jk21.pk4",	"assets_jk22.pk4",	   "assets_jk23.pk4", "assets_jk30.pk4",
							"assets_jk31.pk4",	"assets_jk32.pk4",	   "assets_jk33.pk4", "assets_jkx3.pk4",
							"maps_jk2.pk4",		"maps_jk3.pk4" };
	for ( const char *name : fixed ) {
		if ( !idStr::Cmp( leaf, name ) ) {
			return true;
		}
	}
	// Audio starts in assets_jk22.pk4 or assets_jk32.pk4. Only the
	// following fifteen signed-length volumes belong to that same owner.
	if ( !idStr::Cmpn( leaf, "assets_jk22_", 12 ) || !idStr::Cmpn( leaf, "assets_jk32_", 12 ) ) {
		const char *number = leaf + 12;
		return ( ( number[ 0 ] == '0' && number[ 1 ] >= '1' && number[ 1 ] <= '9' ) ||
				 ( number[ 0 ] == '1' && number[ 1 ] >= '0' && number[ 1 ] <= '5' ) ) &&
			   !idStr::Cmp( number + 2, ".pk4" );
	}
	for ( int i = 0; i < MapCount( ); ++i ) {
		idStr id = MapEntry( i ).id;
		id.Replace( "/", "_" );
		if ( "maps_" + id + ".pk4" == leaf || "compiled_" + id + ".pk4" == leaf ) {
			return true;
		}
	}
	return false;
}

static bool PublicationHash( const idStr &path, idStr &digest ) {
	const openq4::DurableReadResult state = openq4::DurableStatusExact( path );
	if ( state == openq4::DurableReadResult::Missing ) {
		digest = "-";
		return true;
	}
	if ( state != openq4::DurableReadResult::Present ) {
		return false;
	}
	idFileLocal file( fileSystem->OpenExplicitFileRead( path ) );
	if ( !static_cast<idFile *>( file ) || file->Length( ) < 0 ) {
		return false;
	}
	idCrypto::SHA256Stream stream;
	byte				   data[ 16384 ];
	for ( int left = file->Length( ); left > 0; ) {
		const int size = Min( int( sizeof( data ) ), left );
		if ( file->Read( data, size ) != size ) {
			return false;
		}
		stream.Update( data, size );
		left -= size;
	}
	digest = FinishFingerprint( stream );
	return true;
}

static bool TestPublication( const char *osDirectory );

class publication_t {
	struct member_t {
		idStr leaf;
		idStr oldHash;
		idStr newHash;
		idStr live;
		idStr backup;
		idStr pending;
		bool  reserved = false;
		bool  retain   = false;
	};

	openq4::DurableFileLease lease;
	idStr					 root;
	idStr					 journal;
	idStr					 error;
	idList<member_t>		 members;
	bool					 claimed = false;

	bool Fail( const char *message ) {
		error = message;
		return false;
	}

	member_t *Find( const char *leaf ) {
		for ( int i = 0; i < members.Num( ); ++i ) {
			if ( members[ i ].leaf == leaf ) {
				return &members[ i ];
			}
		}
		return NULL;
	}

	bool CompleteGroup( ) {
		const member_t *cfg	 = Find( "installation.cfg" );
		const member_t *sums = Find( "installation.sha256" );
		return members.Num( ) &&
			   ( ( !cfg && !sums ) || ( cfg && sums && ( cfg->newHash == "-" ) == ( sums->newHash == "-" ) ) );
	}

	idStr Record( bool ready ) const {
		idStr data = ready ? "jkxPublish 1 ready\n" : "jkxPublish 1 writing\n";
		for ( int i = 0; i < members.Num( ); ++i ) {
			const member_t &item = members[ i ];
			if ( ready || item.reserved ) {
				data += va( "\"%s\" \"%s\" \"%s\"%s\n", item.leaf.c_str( ), ready ? item.oldHash.c_str( ) : "-",
							ready ? item.newHash.c_str( ) : "-", ready && item.retain ? " retain" : "" );
			}
		}
		char digest[ 65 ];
		HashSourceBytes( reinterpret_cast<const byte *>( data.c_str( ) ), data.Length( ), digest );
		data += va( "complete \"%s\"\n", digest );
		return data;
	}

	bool WriteJournal( bool ready ) {
		const idStr record = Record( ready );
		const bool	ok	   = claimed ? openq4::DurableReplaceExact( journal, record, record.Length( ) )
									 : openq4::DurableCreateExact( journal, record, record.Length( ) );
		if ( !ok ) {
			return Fail( "could not persist publication intent" );
		}
		claimed = true;
		return true;
	}

	bool ReadJournal( bool &ready ) {
		idFileLocal file( fileSystem->OpenExplicitFileRead( journal ) );
		if ( !static_cast<idFile *>( file ) || file->Length( ) <= 0 || file->Length( ) > 65536 ) {
			return false;
		}
		const int	 size = file->Length( );
		idList<char> data;
		data.SetNum( size + 1 );
		if ( file->Read( data.Ptr( ), size ) != size || memchr( data.Ptr( ), 0, size ) ) {
			return false;
		}
		data[ size ] = 0;
		idLexer lexer( LEXFL_NOFATALERRORS | LEXFL_NOSTRINGESCAPECHARS | LEXFL_NOSTRINGCONCAT );
		if ( !lexer.LoadMemory( data.Ptr( ), size, "JKX publication" ) || !lexer.ExpectTokenString( "jkxPublish" ) ||
			 !lexer.ExpectTokenString( "1" ) ) {
			return false;
		}
		ready = lexer.CheckTokenString( "ready" );
		if ( !ready && !lexer.ExpectTokenString( "writing" ) ) {
			return false;
		}
		while ( !lexer.CheckTokenString( "complete" ) ) {
			idToken leaf;
			idToken oldHash;
			idToken newHash;
			if ( !CachedField( lexer, leaf ) || !PublicationLeaf( leaf ) || Find( leaf ) ||
				 !CachedField( lexer, oldHash ) || !CachedField( lexer, newHash ) ||
				 ( ready && ( ( newHash != "-" && !CacheHex( newHash ) ) ||
							  ( oldHash != "-" && !CacheHex( oldHash ) ) || ( oldHash == "-" && newHash == "-" ) ) ) ) {
				return false;
			}
			member_t &item = members.Alloc( );
			item.leaf	   = leaf;
			item.oldHash   = oldHash;
			item.newHash   = newHash;
			item.reserved  = !ready || newHash != "-";
			item.retain	   = ready && lexer.CheckTokenString( "retain" );
			if ( item.retain && ( oldHash == "-" || newHash == "-" || !leaf.CheckExtension( ".pk4" ) ) ) {
				return false;
			}
		}
		// Exact reserialization also checks the digest, trailer and end of file.
		return !lexer.HadError( ) && members.Num( ) && ( !ready || CompleteGroup( ) ) && Record( ready ) == data.Ptr( );
	}

	bool Inspect( member_t &item ) {
		const idStr path = root + item.leaf;
		return PublicationHash( path, item.live ) && PublicationHash( path + ".previous", item.backup ) &&
			   PublicationHash( path + ".pending", item.pending );
	}

	// A mismatched installed pack might be a manual edit. Keep its exact bytes
	// after a successful repair, even if cleanup resumes on the next launch.
	bool KeepOriginal( const member_t &item, bool commit ) {
		const idStr source = root + item.leaf + ".previous";
		const idStr saved  = root + item.leaf + ".damaged-" + item.oldHash;
		idStr		hash;
		if ( !PublicationHash( saved, hash ) || ( hash != "-" && hash != item.oldHash ) ) {
			return Fail( "repair backup path occupied" );
		}
		if ( !commit ) {
			return true;
		}
		bool moved = false;
		if ( hash == "-" ? !openq4::DurableMoveExact( source, saved, moved ) : !openq4::DurableRemoveExact( source ) ) {
			return Fail( "cannot retain modified installation file" );
		}
		common->Printf( "jkxQ3Convert: retained modified package %s\n", saved.c_str( ) );
		return true;
	}

	// If every live digest is new, the generation is complete, including
	// when cleanup was interrupted. Otherwise preflight the entire rollback
	// before touching a single path. Never remove an unrecognized file.
	bool Resolve( bool &installed ) {
		installed = true;
		for ( int i = 0; i < members.Num( ); ++i ) {
			member_t &item = members[ i ];
			if ( !Inspect( item ) || ( item.live != "-" && item.live != item.oldHash && item.live != item.newHash ) ||
				 ( item.backup != "-" && item.backup != item.oldHash ) ||
				 ( item.pending != "-" && item.pending != item.newHash ) ) {
				return Fail( "unexpected publication file or digest" );
			}
			installed = installed && item.live == item.newHash;
		}
		if ( !installed ) {
			for ( int i = 0; i < members.Num( ); ++i ) {
				const member_t &item = members[ i ];
				if ( item.live != item.oldHash && item.backup != item.oldHash ) {
					return Fail( "previous generation is incomplete" );
				}
			}
		}
		for ( int i = 0; i < members.Num( ); ++i ) {
			const member_t &item = members[ i ];
			const idStr		path = root + item.leaf;
			if ( !installed && item.live != item.oldHash ) {
				bool moved = false;
				if ( ( item.live != "-" && !openq4::DurableRemoveExact( path ) ) ||
					 ( item.backup != "-" && !openq4::DurableMoveExact( path + ".previous", path, moved ) ) ) {
					return Fail( "cannot restore publication backup" );
				}
			} else if ( installed && item.retain && item.backup != "-" ) {
				if ( !KeepOriginal( item, true ) ) {
					return false;
				}
			} else if ( item.backup != "-" && !openq4::DurableRemoveExact( path + ".previous" ) ) {
				return Fail( "cannot retire publication backup" );
			}
			if ( item.pending != "-" && !openq4::DurableRemoveExact( path + ".pending" ) ) {
				return Fail( "cannot retire publication pending file" );
			}
		}
		return openq4::DurableRemoveExact( journal ) || Fail( "cannot retire publication journal" );
	}

	bool Recover( ) {
		const openq4::DurableReadResult state = openq4::DurableStatusExact( journal );
		if ( state == openq4::DurableReadResult::Missing ) {
			return true;
		}
		bool ready = false;
		if ( state != openq4::DurableReadResult::Present || !ReadJournal( ready ) ) {
			return Fail( "invalid publication journal" );
		}
		if ( ready ) {
			bool installed = false;
			return Resolve( installed );
		}
		for ( int i = 0; i < members.Num( ); ++i ) {
			if ( !openq4::DurableRemoveExact( root + members[ i ].leaf + ".pending" ) ) {
				return Fail( "cannot discard interrupted stream" );
			}
		}
		return openq4::DurableRemoveExact( journal ) || Fail( "cannot retire publication intent" );
	}

	bool Prepare( ) {
		if ( !CompleteGroup( ) ) {
			return Fail( "incomplete publication group" );
		}
		for ( int i = 0; i < members.Num( ); ++i ) {
			member_t &item = members[ i ];
			if ( !Inspect( item ) || item.backup != "-" || item.pending != item.newHash ) {
				return Fail( "publication pending digest mismatch or occupied backup" );
			}
			if ( !item.oldHash.IsEmpty( ) && item.live != item.oldHash ) {
				return Fail( "publication source changed" );
			}
			if ( item.retain && !KeepOriginal( item, false ) ) {
				return false;
			}
			item.oldHash = item.live;
		}
		return WriteJournal( true );
	}

	bool Install( const member_t &item ) {
		if ( item.oldHash == item.newHash ) {
			return true;
		}
		const idStr path  = root + item.leaf;
		bool		moved = false;
		return ( item.oldHash == "-" || openq4::DurableMoveExact( path, path + ".previous", moved ) ) &&
			   ( item.newHash == "-" || openq4::DurableMoveExact( path + ".pending", path, moved ) );
	}

	friend bool TestPublication( const char *osDirectory );

public:
	bool Begin( const char *osDirectory ) {
		if ( lease.IsHeld( ) || !osDirectory || !*osDirectory ) {
			return Fail( "invalid publication directory or already active" );
		}
		error.Clear( );
		members.Clear( );
		claimed = false;
		root	= osDirectory;
		if ( root[ root.Length( ) - 1 ] != '/' && root[ root.Length( ) - 1 ] != PATHSEPERATOR_CHAR ) {
			root += "/";
		}
		journal = root + "jkx-publish.journal";
		if ( !lease.TryAcquire( root + "jkx-publish.lock" ) ) {
			return Fail( "cannot acquire publication lease" );
		}
		if ( !Recover( ) ) {
			lease.Release( );
			return false;
		}
		members.Clear( );
		return true;
	}

	bool Reserve( const char *leaf ) {
		if ( !lease.IsHeld( ) || !error.IsEmpty( ) || !PublicationLeaf( leaf ) || Find( leaf ) ) {
			return Fail( "invalid or duplicate publication reservation" );
		}
		const idStr path = root + leaf;
		if ( openq4::DurableStatusExact( path + ".pending" ) != openq4::DurableReadResult::Missing ||
			 openq4::DurableStatusExact( path + ".previous" ) != openq4::DurableReadResult::Missing ) {
			return Fail( "publication pending file or backup already exists" );
		}
		member_t &item = members.Alloc( );
		item.leaf	   = leaf;
		item.reserved  = true;
		return WriteJournal( false );
	}

	// A caller can also adopt a finished pending file. Only Reserve grants
	// recovery permission to remove unfinished bytes before Prepare.
	bool Add( const char *leaf, const char *expectedSha256, const char *observed = NULL, bool retain = false ) {
		if ( !lease.IsHeld( ) || !error.IsEmpty( ) || !PublicationLeaf( leaf ) || !expectedSha256 ||
			 !CacheHex( expectedSha256 ) ) {
			return Fail( "invalid publication member or digest" );
		}
		member_t *item = Find( leaf );
		if ( !item ) {
			item	   = &members.Alloc( );
			item->leaf = leaf;
		}
		if ( !item->newHash.IsEmpty( ) ||
			 openq4::DurableStatusExact( root + leaf + ".pending" ) != openq4::DurableReadResult::Present ) {
			return Fail( "duplicate or missing pending file" );
		}
		if ( observed ) {
			item->oldHash = observed;
			item->retain  = retain && item->oldHash != "-" && item->oldHash != expectedSha256;
		}
		item->newHash = expectedSha256;
		return true;
	}

	// Removals participate only in the sealed journal. Before Prepare there
	// is no staged artifact to clean up and the original stays live.
	bool Remove( const char *leaf, const char *expectedOldSha256 ) {
		if ( !lease.IsHeld( ) || !error.IsEmpty( ) || !PublicationLeaf( leaf ) || Find( leaf ) || !expectedOldSha256 ||
			 !CacheHex( expectedOldSha256 ) ) {
			return Fail( "invalid publication removal or digest" );
		}
		const idStr path = root + leaf;
		idStr		live;
		if ( openq4::DurableStatusExact( path + ".pending" ) != openq4::DurableReadResult::Missing ||
			 openq4::DurableStatusExact( path + ".previous" ) != openq4::DurableReadResult::Missing ||
			 !PublicationHash( path, live ) || live != expectedOldSha256 ) {
			return Fail( "publication removal source mismatch or occupied sidecar" );
		}
		member_t &item = members.Alloc( );
		item.leaf	   = leaf;
		item.oldHash   = live;
		item.newHash   = "-";
		return true;
	}

	bool Commit( ) {
		if ( !lease.IsHeld( ) ) {
			return Fail( "publication lease not held" );
		}
		bool success = error.IsEmpty( ) && Prepare( );
		if ( success ) {
			for ( int i = 0; i < members.Num( ); ++i ) {
				if ( !Install( members[ i ] ) ) {
					success = Fail( "publication rename failed" );
					break;
				}
			}
			bool installed = false;
			success		   = Resolve( installed ) && installed && success;
			if ( !success && error.IsEmpty( ) ) {
				Fail( "publication rolled back" );
			}
		}
		lease.Release( );
		return success;
	}

	const char *Error( ) const {
		return error.c_str( );
	}
};

static bool RecoverPublication( const char *osDirectory ) {
	publication_t recovery;
	return recovery.Begin( osDirectory );
}

static bool TestPublication( const char *osDirectory ) {
	const char *invalidVolumes[] = { "assets_jk22_00.pk4",	"assets_jk32_16.pk4", "assets_jk22_1.pk4",
									 "assets_jk22_001.pk4", "assets_jk22_01.PK4", "assets_jk32_09.pk4.tmp",
									 "assets_jk21_01.pk4",	"assets_jkx2_01.pk4", "assets_jk32_",
									 "assets_jk22_0" };
	for ( const char *leaf : invalidVolumes ) {
		if ( PublicationLeaf( leaf ) ) {
			return false;
		}
	}
	for ( int i = 1; i <= 15; ++i ) {
		if ( !PublicationLeaf( va( "assets_jk22_%02d.pk4", i ) ) ||
			 !PublicationLeaf( va( "assets_jk32_%02d.pk4", i ) ) ) {
			return false;
		}
	}
	if ( PublicationLeaf( "../assets_jk20.pk4" ) || PublicationLeaf( "jkx.pk4" ) ||
		 PublicationLeaf( "assets_jk24.pk4" ) || !PublicationLeaf( "compiled_jk2_pit.pk4" ) ||
		 !PublicationLeaf( "maps_jk2.pk4" ) || !PublicationLeaf( "maps_jk3.pk4" ) ||
		 !PublicationLeaf( "maps_jk2_pit.pk4" ) || !PublicationLeaf( "maps_jk3_yavin1b.pk4" ) ||
		 PublicationLeaf( "maps_jkx.pk4" ) || PublicationLeaf( "maps_jk2_.pk4" ) ||
		 PublicationLeaf( "maps_jk3.pk4.tmp" ) || PublicationLeaf( "compiled_jk2.pk4" ) ) {
		return false;
	}
	const char *pack	= "assets_jk20.pk4";
	const char *stale	= "assets_jk21.pk4";
	const char *files[] = { pack, "installation.cfg", "installation.sha256" };
	char		oldHash[ 65 ];
	char		newHash[ 65 ];
	HashSourceBytes( reinterpret_cast<const byte *>( "old" ), 3, oldHash );
	HashSourceBytes( reinterpret_cast<const byte *>( "new" ), 3, newHash );
	idStr root;
	{
		publication_t writer;
		if ( !writer.Begin( osDirectory ) || RecoverPublication( osDirectory ) ) {
			return false;
		}
		root = writer.root;
		for ( const char *leaf : files ) {
			if ( openq4::DurableStatusExact( root + leaf ) != openq4::DurableReadResult::Missing ) {
				return false;
			}
		}
		if ( !openq4::DurableCreateExact( root + pack, "old", 3 ) ||
			 !openq4::DurableCreateExact( root + stale + ".pending", "old", 3 ) || writer.Reserve( stale ) ) {
			return false;
		}
	}
	// Abandoned stream, bad digest and missing half of the record pair.
	for ( int fault = 0; fault < 3; ++fault ) {
		publication_t writer;
		const char	 *leaf = fault == 2 ? files[ 1 ] : pack;
		if ( !writer.Begin( osDirectory ) || !writer.Reserve( leaf ) ||
			 !openq4::DurableCreateExact( root + leaf + ".pending", "new", 3 ) ||
			 ( fault && ( !writer.Add( leaf, fault == 1 ? oldHash : newHash ) || writer.Commit( ) ) ) ) {
			return false;
		}
	}
	// Interrupt after backup, after replacement, after adding a new file, then after
	// installing the entire set. Finally exercise a regular no-change commit.
	for ( int count = 0; count <= 4; ++count ) {
		{
			publication_t writer;
			if ( !writer.Begin( osDirectory ) ) {
				return false;
			}
			for ( const char *leaf : files ) {
				if ( !writer.Reserve( leaf ) || !openq4::DurableCreateExact( root + leaf + ".pending", "new", 3 ) ||
					 !writer.Add( leaf, newHash ) ) {
					return false;
				}
			}
			if ( count == 4 ) {
				if ( !writer.Commit( ) ) {
					return false;
				}
			} else {
				if ( !writer.Prepare( ) ) {
					return false;
				}
				bool moved = false;
				if ( !count && !openq4::DurableMoveExact( root + pack, root + pack + ".previous", moved ) ) {
					return false;
				}
				for ( int i = 0; i < count; ++i ) {
					if ( !writer.Install( writer.members[ i ] ) ) {
						return false;
					}
				}
			}
		}
		if ( !RecoverPublication( osDirectory ) || !RecoverPublication( osDirectory ) ) {
			return false;
		}
		idStr digest;
		for ( const char *leaf : files ) {
			const char *expected = count >= 3 ? newHash : ( leaf == pack ? oldHash : "-" );
			if ( !PublicationHash( root + leaf, digest ) || digest != expected ||
				 !PublicationHash( root + leaf + ".previous", digest ) || digest != "-" ||
				 !PublicationHash( root + leaf + ".pending", digest ) || digest != "-" ) {
				return false;
			}
		}
		if ( !PublicationHash( root + stale + ".pending", digest ) || digest != oldHash ) {
			return false;
		}
	}
	// No removal may claim someone else's sidecar or trust an absent,
	// changed, or already scheduled member.
	for ( int fault = 0; fault < 5; ++fault ) {
		publication_t writer;
		if ( !writer.Begin( osDirectory ) || ( fault == 0 && writer.Remove( pack, oldHash ) ) ||
			 ( fault == 1 && writer.Remove( stale, oldHash ) ) ||
			 ( fault == 2 && ( !writer.Remove( pack, newHash ) || writer.Remove( pack, newHash ) ) ) ||
			 ( fault == 3 && ( !writer.Remove( files[ 1 ], newHash ) || writer.Commit( ) ) ) ||
			 ( fault == 4 && ( !writer.Remove( pack, newHash ) ||
							   !openq4::DurableReplaceExact( root + pack, "old", 3 ) || writer.Commit( ) ) ) ) {
			return false;
		}
	}
	idStr digest;
	if ( !PublicationHash( root + pack, digest ) || digest != oldHash ||
		 !openq4::DurableReplaceExact( root + pack, "new", 3 ) ) {
		return false;
	}
	// Remove one pack and retain an updated record pair. Stop during
	// staging, after sealing, after each rename, and during cleanup.
	for ( int count = -1; count <= 3; ++count ) {
		{
			publication_t writer;
			if ( !writer.Begin( osDirectory ) || !writer.Remove( pack, newHash ) ) {
				return false;
			}
			for ( int i = 1; i < 3; ++i ) {
				if ( !writer.Reserve( files[ i ] ) ||
					 !openq4::DurableCreateExact( root + files[ i ] + ".pending", "old", 3 ) ||
					 !writer.Add( files[ i ], oldHash ) ) {
					return false;
				}
			}
			if ( count >= 0 && !writer.Prepare( ) ) {
				return false;
			}
			for ( int i = 0; i < count; ++i ) {
				if ( !writer.Install( writer.members[ i ] ) ) {
					return false;
				}
			}
			if ( count == 3 && !openq4::DurableRemoveExact( root + pack + ".previous" ) ) {
				return false;
			}
		}
		if ( !RecoverPublication( osDirectory ) || !RecoverPublication( osDirectory ) ) {
			return false;
		}
		for ( const char *leaf : files ) {
			const char *expected = count == 3 ? ( leaf == pack ? "-" : oldHash ) : newHash;
			if ( !PublicationHash( root + leaf, digest ) || digest != expected ||
				 !PublicationHash( root + leaf + ".previous", digest ) || digest != "-" ||
				 !PublicationHash( root + leaf + ".pending", digest ) || digest != "-" ) {
				return false;
			}
		}
	}
	// Removing the final title can retire the index itself in one group.
	{
		publication_t writer;
		if ( !writer.Begin( osDirectory ) || !writer.Remove( files[ 1 ], oldHash ) ||
			 !writer.Remove( files[ 2 ], oldHash ) || !writer.Commit( ) ) {
			return false;
		}
	}
	for ( const char *leaf : files ) {
		if ( !PublicationHash( root + leaf, digest ) || digest != "-" ||
			 !PublicationHash( root + leaf + ".previous", digest ) || digest != "-" ) {
			return false;
		}
	}
	return PublicationHash( root + stale + ".pending", digest ) && digest == oldHash &&
		   openq4::DurableRemoveExact( root + stale + ".pending" );
}
