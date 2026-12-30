// Copyright (C) 2026 JKX
// Scene exporters open several seekable outputs at once, then promote them
// in dependency order. Keep the final spelling and a byte range per path.
// Closed files share one append-only spool until sorted PK4 publication.
class sceneStore_t : public idFileOverlay, public campaignOutput_t {
	static constexpr int maxMember	 = 512 * 1024 * 1024;
	static constexpr int maxBuffered = 768 * 1024 * 1024;

	struct entry_t {
		idStr path;
		idStr scene;
		Sint64 offset	   = 0;
		int	  length  = -1;
		bool  writing = false;
		bool  sharedScene = false;

		bool MapOutput( ) const {
			return sharedScene || !scene.IsEmpty( );
		}
	};

	idList<entry_t> entries;
	idHashIndex		names;
	idStr			scratch;
	idStr			scene;
	// All of one title's uncompressed worlds can exceed idFile's signed
	// 32-bit file range. Keep a single random-access stream for the spool
	// while exposing ordinary bounded idFile members to the exporters.
	SDL_IOStream   *spool	 = NULL;
	Sint64			end		 = 0;
	int				buffered = 0;
	int				writers	 = 0;
	bool			failed	 = false;

	bool Fail( const char *reason, const char *path ) {
		if ( !failed ) {
			common->Warning( "jkxQ3Convert: scene store %s (%s)", reason, path ? path : "" );
		}
		failed = true;
		return false;
	}

	// Explicit OS paths, retail reads and unrelated engine traffic (logs,
	// profiles, screenshots) never enter this relative-output namespace.
	static bool Handles( const char *path ) {
		if ( !path ) {
			return false;
		}
		const size_t length	 = strcspn( path, "/\\" );
		const char	*roots[] = { "af",	   "anims",		 "dds",		 "def",		"effects", "env",		"fonts",
								 "guis",   "jobs",		 "lights",	 "lipsync", "maps",	   "materials", "models",
								 "music",  "q3campaign", "reports",	 "script",	"scripts", "skins",		"sound",
								 "source", "strings",	 "textures", "video" };
		for ( const char *root : roots ) {
			if ( length == strlen( root ) && !idStr::Icmpn( path, root, int( length ) ) ) {
				return true;
			}
		}
		return false;
	}

	int Find( const char *path, bool create = false ) {
		char key[ 512 ];
		if ( !Good( ) || !Handles( path ) || !archiveView_t::Normalize( path, key ) || strchr( path, '\\' ) ) {
			Fail( "invalid path", path );
			return -1;
		}
		const int hash = names.GenerateKey( key, false );
		for ( int i = names.First( hash ); i >= 0; i = names.Next( i ) ) {
			if ( !entries[ i ].path.Icmp( key ) ) {
				if ( create && entries[ i ].path != path ) {
					Fail( "case collision", path );
					return -1;
				}
				return i;
			}
		}
		if ( !create ) {
			return -1;
		}
		if ( entries.Num( ) >= 262144 ) {
			Fail( "path limit exceeded", path );
			return -1;
		}
		const int index		  = entries.Num( );
		entries.Alloc( ).path = path;
		names.Add( hash, index );
		return index;
	}

	bool Append( int index, const byte *data, int length ) {
		entry_t &entry = entries[ index ];
		if ( !Good( ) || length < 0 || length > maxMember || entry.length >= 0 || entry.writing ||
			 ( length && !data ) ) {
			return Fail( "duplicate or invalid member", entry.path );
		}
		entry.offset	  = end;
		entry.scene		  = scene;
		entry.sharedScene = false;
		if ( length && ( SDL_SeekIO( spool, end, SDL_IO_SEEK_SET ) != end ||
						 SDL_WriteIO( spool, data, length ) != size_t( length ) ) ) {
			return Fail( "spool write failed", entry.path );
		}
		end += length;
		entry.length = length;
		return true;
	}

	bool Load( Sint64 offset, int length, idList<byte> &bytes ) {
		if ( offset < 0 || length < 0 || offset > end - length ||
			 SDL_SeekIO( spool, offset, SDL_IO_SEEK_SET ) != offset ) {
			return Fail( "spool read failed", scratch );
		}
		bytes.SetNum( length );
		if ( length && SDL_ReadIO( spool, bytes.Ptr( ), length ) != size_t( length ) ) {
			bytes.Clear( );
			return Fail( "truncated member", scratch );
		}
		return true;
	}

	class writer_t : public idFile_Memory {
		sceneStore_t &store;
		const int	  index;

	public:
		writer_t( sceneStore_t &owner, int slot )
			: idFile_Memory( owner.entries[ slot ].path ), store( owner ), index( slot ) {
			store.entries[ index ].writing = true;
			++store.writers;
		}

		~writer_t( ) override {
			store.entries[ index ].writing = false;
			--store.writers;
			store.buffered -= Length( );
			if ( store.Good( ) ) {
				store.Append( index, reinterpret_cast<const byte *>( GetDataPtr( ) ), Length( ) );
			}
		}

		int Write( const void *data, int size ) override {
			if ( !store.Good( ) || size < 0 || size > maxMember - Tell( ) ||
				 Tell( ) + size - Length( ) > maxBuffered - store.buffered || ( size && !data ) ) {
				store.Fail( "output exceeds buffer budget", GetName( ) );
				return 0;
			}
			const int prior = Length( );
			const int wrote = idFile_Memory::Write( data, size );
			store.buffered += Length( ) - prior;
			if ( wrote != size ) {
				store.Fail( "short member write", GetName( ) );
			}
			return wrote;
		}

		bool Sync( ) override {
			return store.Good( );
		}
	};

	// Filesystem length probes never need to materialize the member.
	class reader_t : public idFile_Memory {
		sceneStore_t &store;
		const Sint64  offset;
		const int	  size;
		idList<byte>  bytes;
		bool		  loaded = false;

		bool Load( ) {
			if ( !loaded ) {
				if ( !store.Good( ) || !store.Load( offset, size, bytes ) ) {
					return false;
				}
				SetData( reinterpret_cast<const char *>( bytes.Ptr( ) ), size );
				loaded = true;
			}
			return true;
		}

	public:
		reader_t( sceneStore_t &owner, const entry_t &entry )
			: idFile_Memory( entry.path ), store( owner ), offset( entry.offset ), size( entry.length ) {
		}

		int Length( ) override {
			return size;
		}

		int Read( void *data, int count ) override {
			return Load( ) ? idFile_Memory::Read( data, count ) : 0;
		}

		int Seek( long position, fsOrigin_t origin ) override {
			return Load( ) ? idFile_Memory::Seek( position, origin ) : -1;
		}
	};

	// Only immutable members surviving the campaign merge can be restored.
	idStr		  inputKey;
	idStr		  sceneKey;
	idDict		  records;
	archiveView_t previous;

public:
	bool BeginReuse( const char *base, const idStrList &sources, const char *title, const productIndex_t &index );
	bool RestoreScene( const char *recipe, bool &restored ) override;
	bool RecordScene( ) override;

	const char *Record( const char *key ) const {
		return records.GetString( key );
	}

	void CloseReuse( ) {
		previous.Close( );
	}
	sceneStore_t( )									= default;
	sceneStore_t( const sceneStore_t & )			= delete;
	sceneStore_t &operator=( const sceneStore_t & ) = delete;

	~sceneStore_t( ) {
		assert( !writers );
		if ( spool ) {
			SDL_CloseIO( spool );
		}
		if ( !scratch.IsEmpty( ) && !openq4::DurableRemoveExact( scratch ) ) {
			common->Warning( "jkxQ3Convert: cannot remove scene spool %s", scratch.c_str( ) );
		}
	}

	bool Begin( const char *scratchOSPath ) {
		if ( failed || spool || !scratchOSPath || !openq4::DurableCreateExact( scratchOSPath, "", 0 ) ) {
			return Fail( "cannot reserve spool", scratchOSPath );
		}
		scratch = scratchOSPath;
		spool	= SDL_IOFromFile( scratch, "r+b" );
		return spool != NULL || Fail( "cannot open spool", scratch );
	}

	bool Good( ) const {
		return spool && !failed;
	}

	bool HasOutput( const char *path ) override {
		// During export, a catalog requirement can be satisfied by a verified
		// title pack. Only actual spool entries participate in publication.
		if ( activeConversion && activeConversion->media &&
			 ( activeConversion->installedSounds.FindKey( path ) ||
			   activeConversion->installedImages.FindKey( path ) ) ) {
			return true;
		}
		const int i = Find( path );
		return i >= 0 && entries[ i ].length > 0;
	}

	bool SelectScene( const char *id ) override {
		return SelectScene( id, false );
	}

	bool SelectScene( const char *id, bool includeSharedScene ) {
		if ( !Good( ) || writers || ( id && !FindInstalledMap( id ) ) ) {
			return false;
		}
		scene = id ? id : "";
		// Each scene can read the common prerequisites, but must resolve its
		// own dependencies independently of export order. A previous join
		// may already have folded identical map outputs (e.g. sky faces).
		// Only post-processing an existing scene needs those folded files.
		names.Clear( );
		for ( int i = 0; i < entries.Num( ); ++i ) {
			entry_t &entry = entries[ i ];
			if ( entry.length < 0 || ( id && ( ( entry.sharedScene && !includeSharedScene ) ||
											   ( !entry.scene.IsEmpty( ) && entry.scene != scene ) ) ) ) {
				continue;
			}
			const int prior = Find( entry.path );
			if ( prior < 0 ) {
				if ( !Good( ) ) {
					return false;
				}
				names.Add( names.GenerateKey( entry.path, false ), i );
				continue;
			}
			entry_t		&other = entries[ prior ];
			idList<byte> left;
			idList<byte> right;
			if ( entry.path != other.path || entry.length != other.length ||
				 !Load( entry.offset, entry.length, left ) || !Load( other.offset, other.length, right ) ||
				 ( entry.length && memcmp( left.Ptr( ), right.Ptr( ), entry.length ) ) ) {
				return Fail( "conflicting scene outputs", entry.path );
			}
			// Shared scene outputs become visible to every scene, but still
			// belong to the installed map pack unless a common input owns them.
			other.sharedScene = other.MapOutput( ) && entry.MapOutput( );
			other.scene.Clear( );
			entry.length = -1;
		}
		return true;
	}

	bool PromoteCampaign( bool sharedScene ) override {
		// Copy the name before promotion. Adding the target can move entries.
		const int count = entries.Num( );
		for ( int i = 0; i < count; ++i ) {
			if ( entries[ i ].length < 0 || entries[ i ].path.Cmpn( "q3campaign/", 11 ) ) {
				continue;
			}
			entries[ i ].sharedScene = sharedScene;
			const idStr from		 = entries[ i ].path;
			bool		promoted = false;
			if ( idStr::CheckExtension( from, ".pending" ) || !Promote( from, from.c_str( ) + 11, promoted ) ||
				 !promoted ) {
				return Fail( "incomplete campaign output", from );
			}
		}
		return Good( );
	}

	enum class group_t {
		ORIGINAL,
		MAPS,
		ASSETS
	};

	bool Paths( idStrList &sorted, const char *owner = NULL, group_t group = group_t::ORIGINAL ) const {
		sorted.Clear( );
		if ( !Good( ) || writers ) {
			return false;
		}
		for ( int i = 0; i < entries.Num( ); ++i ) {
			const entry_t &entry	= entries[ i ];
			const bool	   selected = group == group_t::ORIGINAL ? ( !owner || entry.scene == owner )
																 : entry.MapOutput( ) == ( group == group_t::MAPS );
			if ( entry.length >= 0 && selected ) {
				char key[ 512 ];
				if ( !archiveView_t::Normalize( entries[ i ].path, key ) ) {
					return false;
				}
				sorted.Append( key );
			}
		}
		sorted.Sort( );
		return true;
	}

	// SelectScene isolates sibling outputs during conversion. Reproduce that
	// view here, including common map assets and any parent materials/models.
	// The package still has its own independent integrity check. Scripts and
	// rule receipts can change without altering dmap's inputs.
	bool CompileDigest( const mapEntry_t &map, idStr &digest ) {
		idStrList paths;
		if ( !Paths( paths, NULL, group_t::MAPS ) ) {
			return false;
		}
		const idStr			   source = idStr( "maps/" ) + map.id + ".map";
		idCrypto::SHA256Stream stream;
		FingerprintText( stream, "jkx.compile.inputs.1" );
		bool found = false;
		for ( int i = 0; i < paths.Num( ); ++i ) {
			const idStr &path  = paths[ i ];
			const int	 index = Find( path );
			if ( index < 0 ) {
				return false;
			}
			const entry_t &entry = entries[ index ];
			if ( !entry.sharedScene && entry.scene != map.id && !( map.derived && entry.scene == map.source ) ) {
				continue;
			}
			if ( idStr::CheckExtension( path, ".map" ) && path != source ) {
				continue;
			}
			if ( idStr::CheckExtension( path, ".rules.sha256" ) || idStr::CheckExtension( path, ".entities.json" ) ||
				 idStr::CheckExtension( path, ".script" ) || idStr::CheckExtension( path, ".sightgrid" ) ||
				 idStr::CheckExtension( path, ".waypoints" ) || idStr::CheckExtension( path, ".lipsync" ) ||
				 !path.Cmpn( "reports/", 8 ) ) {
				continue;
			}
			found |= path == source;
			FingerprintText( stream, path );
			FingerprintNumber( stream, static_cast<uint32_t>( entry.length ) );
			if ( SDL_SeekIO( spool, entry.offset, SDL_IO_SEEK_SET ) != entry.offset ) {
				return false;
			}
			byte block[ 32768 ];
			for ( int left = entry.length; left > 0; ) {
				const int size = Min( left, static_cast<int>( sizeof( block ) ) );
				if ( SDL_ReadIO( spool, block, size ) != size_t( size ) ) {
					return false;
				}
				stream.Update( block, size );
				left -= size;
			}
		}
		digest = FinishFingerprint( stream );
		return found;
	}

	bool Fetch( const char *path, idList<byte> &bytes ) {
		bytes.Clear( );
		const int i = Find( path );
		return i >= 0 && entries[ i ].length >= 0 && Load( entries[ i ].offset, entries[ i ].length, bytes );
	}

	bool Store( const char *path, const byte *data, int size, const char *owner = NULL ) {
		const int i = Find( path, true );
		if ( i < 0 || !Append( i, data, size ) ) {
			return false;
		}
		if ( owner ) {
			entries[ i ].scene = owner;
		}
		return true;
	}

	bool Read( const char *path, idFile *&file ) override {
		if ( !Handles( path ) ) {
			return false;
		}
		const int i = Find( path );
		if ( !Good( ) ) {
			file = NULL;
			return true;
		}
		if ( i < 0 || entries[ i ].length < 0 ) {
#ifdef JKX_SETUP
			return ReadInstalledImage( path, file );
#else
			return false;
#endif
		}
		file = new reader_t( *this, entries[ i ] );
		return true;
	}

	bool Write( const char *path, idFile *&file ) override {
		if ( !Handles( path ) ) {
			return false;
		}
		file		= NULL;
		const int i = Find( path, true );
		if ( i >= 0 ) {
			if ( entries[ i ].length >= 0 || entries[ i ].writing ) {
				Fail( "duplicate output", path );
			} else {
				file = new writer_t( *this, i );
			}
		}
		return true;
	}

	bool Promote( const char *from, const char *to, bool &result ) override {
		if ( !Handles( from ) && !Handles( to ) ) {
			return false;
		}
		result			 = false;
		const int source = Find( from );
		const int target = Find( to, true );
		if ( source < 0 || target < 0 || source == target || entries[ source ].length < 0 ||
			 entries[ target ].writing || entries[ source ].path != from ) {
			Fail( "invalid promotion", from );
		} else {
			entries[ target ].sharedScene = entries[ source ].sharedScene;
			entries[ target ].offset = entries[ source ].offset;
			entries[ target ].scene	 = entries[ source ].scene;
			// A campaign-wide pass can still emit map-local sidecars.
			if ( entries[ target ].scene.IsEmpty( ) && !idStr::Cmpn( to, "maps/", 5 ) ) {
				idStr id = to + 5;
				id.StripFileExtension( );
				if ( FindInstalledMap( id ) ) {
					entries[ target ].scene = id;
				}
			}
			entries[ target ].length = entries[ source ].length;
			entries[ source ].length = -1;
			result					 = true;
		}
		return true;
	}

	bool Remove( const char *path, bool &result ) override {
		if ( !Handles( path ) ) {
			return false;
		}
		const int i = Find( path );
		result		= Good( );
		if ( i >= 0 ) {
			if ( entries[ i ].writing || entries[ i ].path != path ) {
				result = Fail( "invalid removal", path );
			} else {
				entries[ i ].length = -1;
			}
		}
		return true;
	}
};

static bool TestSceneStore( const char *scratchOSPath ) {
	const char *pending = "maps/jk2/overlay.map.pending";
	const char *path	= "maps/jk2/overlay.map";
	const char *empty	= "models/jk2/overlay.cm";
	{
		sceneStore_t store;
		if ( !store.Begin( scratchOSPath ) ) {
			return false;
		}
		idFileOverlayScope scope( store );
		idFile			  *file = NULL;
		idStrList		   paths;
		if ( store.Write( "logs/overlay.log", file ) || store.Read( "openQ4Config.cfg", file ) ||
			 store.Read( path, file ) || !store.Write( pending, file ) || !file ) {
			return false;
		}
		{
			idFileLocal first( file );
			if ( !store.Write( empty, file ) || !file ) {
				return false;
			}
			idFileLocal second( file );
			if ( first->Write( "xBC", 3 ) != 3 || first->Seek( 0, FS_SEEK_SET ) || first->Write( "A", 1 ) != 1 ||
				 first->Length( ) != 3 || !first->Sync( ) || second->Length( ) || !second->Sync( ) ||
				 store.Paths( paths ) ) {
				return false;
			}
		}
		idList<byte> bytes;
		bool		 result = false;
		if ( !store.Promote( pending, path, result ) || !result || fileSystem->ReadFile( path, NULL ) != 3 ||
			 fileSystem->ReadFile( empty, NULL ) != 0 || !store.Paths( paths ) || paths.Num( ) != 2 ||
			 paths[ 0 ] != path || paths[ 1 ] != empty || !store.Fetch( empty, bytes ) || bytes.Num( ) ||
			 !store.Fetch( path, bytes ) || bytes.Num( ) != 3 || memcmp( bytes.Ptr( ), "ABC", 3 ) ||
			 !store.Read( path, file ) || !file ) {
			return false;
		}
		idFileLocal reader( file );
		char		tail[ 2 ];
		if ( reader->Seek( 1, FS_SEEK_SET ) || reader->Read( tail, 2 ) != 2 || memcmp( tail, "BC", 2 ) ||
			 !store.Remove( path, result ) || !result || store.Fetch( path, bytes ) || !store.Store( path, NULL, 0 ) ||
			 !store.Fetch( path, bytes ) || bytes.Num( ) || !store.Good( ) ) {
			return false;
		}
	}
	{
		sceneStore_t store;
		if ( !store.Begin( scratchOSPath ) ) {
			return false;
		}
		idFileOverlayScope scope( store );
		idStrList		   paths;
		const char		  *program	= "scripts/jk3/common/late.script";
		const idStr		   temp		= idStr( program ) + ".pending";
		const byte		   sample[] = { 1, 0, 3 };
		idList<byte>	   bytes;
		if ( !store.Store( temp, sample, sizeof( sample ) ) || !fileSystem->PromoteFile( temp, program ) ||
			 !store.Paths( paths, NULL, sceneStore_t::group_t::ASSETS ) || paths.Num( ) != 1 || paths[ 0 ] != program ||
			 !store.Fetch( program, bytes ) || bytes.Num( ) != sizeof( sample ) ||
			 memcmp( bytes.Ptr( ), sample, sizeof( sample ) ) ||
			 !store.Paths( paths, NULL, sceneStore_t::group_t::MAPS ) || paths.Num( ) ) {
			return false;
		}
	}
	for ( int conflict = 0; conflict <= 1; ++conflict ) {
		sceneStore_t store;
		idStrList	 paths;
		const byte	 data[] = { 1, 2 };
		const char	*shared = "textures/jk3/common.tga";
		if ( !store.Begin( scratchOSPath ) || !store.Store( "def/base.def", data, 1 ) ||
			 !store.SelectScene( "jk3/yavin1b" ) || !store.Store( shared, data, 1 ) ||
			 !store.Store( "maps/jk3/yavin1b.map", data, 1 ) || !store.SelectScene( "jk3/yavin1" ) ||
			 store.HasOutput( shared ) || !store.HasOutput( "def/base.def" ) ||
			 !store.Store( shared, data + conflict, 1 ) || !store.Store( "maps/jk3/yavin1.map", data, 1 ) ||
			 store.SelectScene( NULL ) != ( conflict == 0 ) ) {
			return false;
		}
		if ( !conflict &&
			 ( !store.Paths( paths, NULL, sceneStore_t::group_t::MAPS ) || paths.Num( ) != 3 || paths[ 2 ] != shared ||
			   !store.Paths( paths, NULL, sceneStore_t::group_t::ASSETS ) || paths.Num( ) != 1 ||
			   paths[ 0 ] != "def/base.def" || !store.Paths( paths, "" ) || paths.Num( ) != 2 ||
			   !store.HasOutput( shared ) || !store.Paths( paths, "jk3/yavin1" ) || paths.Num( ) != 1 ||
			   paths[ 0 ] != "maps/jk3/yavin1.map" || !store.HasOutput( "maps/jk3/yavin1b.map" ) ) ) {
			return false;
		}
		if ( !conflict ) {
			// A third export after a join shares the inputs, but generates
			// its own copy for verification before lighting sees the union.
			if ( !store.SelectScene( "jk3/academy1" ) || store.HasOutput( shared ) ||
				 !store.HasOutput( "def/base.def" ) || !store.Store( shared, data, 1 ) || !store.SelectScene( NULL ) ||
				 !store.SelectScene( "jk3/yavin1", true ) || !store.HasOutput( shared ) || !store.SelectScene( NULL ) ||
				 !store.Paths( paths, NULL, sceneStore_t::group_t::MAPS ) || paths.Num( ) != 3 ) {
				return false;
			}
			const mapEntry_t *map = FindMap( "jk3/yavin1", "sp", false );
			idStr			  baseline;
			idStr			  current;
			if ( !map || !store.CompileDigest( *map, baseline ) || baseline.Length( ) != 64 ||
				 !store.Store( "maps/jk3/yavin1.rules.sha256", data, 1, map->id ) ||
				 !store.Store( "materials/jk3/other.mtr", data, 2, "jk3/yavin1b" ) ||
				 !store.CompileDigest( *map, current ) || current != baseline ||
				 !store.Store( "materials/jk3/local.mtr", data, 2, map->id ) || !store.CompileDigest( *map, current ) ||
				 current == baseline ) {
				return false;
			}
		}
	}
	return openq4::DurableStatusExact( scratchOSPath ) == openq4::DurableReadResult::Missing;
}
