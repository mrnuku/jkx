// A format owner finishes its seekable member before the archive stream
// advances. Keep the spool local to this job, never to the entire package.
struct productMember_t {
	int	  index;
	idStr path;
	idStr owner;
	idStr digest;
	int	  size	   = 0;
	bool  compress = false;
};

static bool PlanMediaMembers( const sourcePlan_t &plan, idList<productMember_t> &members ) {
	const jobGraph_t &graph = plan.Graph( );
	idHashIndex seen( 65536, 65536 );
	members.SetNum( graph.Count( ) );
	for ( int i = 0; i < graph.Count( ); ++i ) {
		const conversionJob_t &job	  = graph.Job( i );
		productMember_t		  &member = members[ i ];
		member.owner				  = job.owner;
		member.index				  = i;
		const char *path			  = job.source;
		if ( job.owner == "assets_jkx0" ) {
			member.path = job.output;
		} else if ( job.handler == "roq" ) {
			member.path = outputNamespace.Assets( "video" ) + ( !idStr::Cmpn( path, "video/", 6 ) ? path + 6 : path );
		} else if ( job.handler == "wave_pcm" || job.handler == "decode_mp3" ) {
			member.path = outputNamespace.Assets( "sound" ) + ( !idStr::Cmpn( path, "sound/", 6 ) ? path + 6 : path );
			member.path.SetFileExtension( "wav" );
		} else {
			member.path =
				outputNamespace.Assets( "textures" ) + ( !idStr::Cmpn( path, "textures/", 9 ) ? path + 9 : path );
		}
		member.compress = job.handler == "tga";
		char normalized[ 512 ];
		if ( !archiveView_t::Normalize( member.path, normalized ) || member.path != normalized ) {
			return false;
		}
		const int hash = seen.GenerateKey( member.path, false );
		for ( int j = seen.First( hash ); j >= 0; j = seen.Next( j ) ) {
			if ( !members[ j ].path.Icmp( member.path ) ) {
				common->Warning( "jkxQ3Convert: conflicting member %s from %s and %s", normalized, path,
								 graph.Job( j ).source.c_str( ) );
				return false;
			}
		}
		seen.Add( hash, i );
	}
	// idList::Sort moves raw bytes. Sort references so embedded idStr
	// storage stays with its owning object.
	idList<ownerProduct_t> order;
	order.SetNum( members.Num( ) );
	for ( int i = 0; i < members.Num( ); ++i ) {
		order[ i ] = { members[ i ].owner.c_str( ), members[ i ].path.c_str( ), i };
	}
	order.Sort( CompareOwnerProducts );
	idList<productMember_t> sorted;
	sorted.SetNum( members.Num( ) );
	for ( int i = 0; i < order.Num( ); ++i ) {
		sorted[ i ] = members[ order[ i ].index ];
	}
	members.Swap( sorted );
	uint64_t volumeBytes = 22;
	int		 volume		 = 0;
	for ( int i = 0; i < members.Num( ); ++i ) {
		productMember_t &member = members[ i ];
		if ( member.owner != "assets_jk22" && member.owner != "assets_jk32" ) {
			continue;
		}
		// Audio and video use ZIP STORE. Account for both file headers
		// and both copies of the path before opening the destination.
		const uint64_t bound = uint64_t( plan.MediaBound( member.index ) ) + 76 + 2 * member.path.Length( );
		if ( volumeBytes + bound > 0x7fffffffu ) {
			++volume;
			volumeBytes = 22;
		}
		if ( volume > 15 ) {
			common->Warning( "jkxQ3Convert: more than 16 audio volumes at %s", member.path.c_str( ) );
			return false;
		}
		if ( volume ) {
			member.owner += va( "_%02d", volume );
		}
		volumeBytes += bound;
	}
	return true;
}

static bool RenderMedia( assetSet_t &assets, const conversionJob_t &job, idFile_Memory &file ) {
	assetReference_t source;
	idList<byte>	 bytes;
	if ( !assets.Find( job.source, source ) || !assets.Read( source, bytes ) ) {
		return false;
	}
	char digest[ 65 ];
	HashSourceBytes( bytes, digest );
	if ( job.sourceDigest != digest ) {
		return false;
	}
	file.SetGranularity( 1024 * 1024 );
	constexpr uint64_t limit = 64u * 1024 * 1024;
	if ( job.handler == "wave_pcm" ) {
		return WriteRetailWave( bytes, file, limit );
	}
	if ( job.handler == "decode_mp3" ) {
		return WriteDecodedMp3( bytes, file, limit );
	}
	return job.settings == "copy" && file.Write( bytes.Ptr( ), bytes.Num( ) ) == bytes.Num( );
}

static idStr ProductOSPath( const idStr &name ) {
	if ( !ConversionContext( ).productDirectory.IsEmpty( ) ) {
		idStr path = ConversionContext( ).productDirectory;
		path.AppendPath( name );
		return path;
	}
	return fileSystem->RelativePathToOSPath( idStr( "products/" ) + name, "fs_savepath" );
}

class productSink_t {
	packWriter_t writer;
	idFile		*file = NULL;
	idStr		 pending;

public:
	productSink_t( )								  = default;
	productSink_t( const productSink_t & )			  = delete;
	productSink_t &operator=( const productSink_t & ) = delete;

	~productSink_t( ) {
		if ( file ) {
			fileSystem->CloseFile( file );
		}
	}

	bool Begin( const char *pack ) {
		if ( !pack ) {
			return true;
		}
		pending = ProductOSPath( idStr( pack ) + ".pending" );
		if ( openq4::DurableStatusExact( pending ) != openq4::DurableReadResult::Missing ) {
			return false;
		}
		file = fileSystem->OpenExplicitFileWrite( pending );
		return file && writer.Begin( *file );
	}

	bool Write( productMember_t &member, idFile_Memory &data ) {
		const byte *bytes = reinterpret_cast<const byte *>( data.GetDataPtr( ) );
		member.size		  = data.Length( );
		char digest[ 65 ];
		HashSourceBytes( bytes, member.size, digest );
		member.digest = digest;
		if ( file ) {
			if ( !writer.Add( member.path, bytes, member.size, member.compress ) ) {
				common->Warning( "jkxQ3Convert: %s", writer.Error( ) );
				return false;
			}
			return true;
		}
		const idStr path = ProductOSPath( member.path );
		if ( openq4::DurableStatusExact( path ) != openq4::DurableReadResult::Missing ) {
			return false;
		}
		idFileLocal loose( fileSystem->OpenExplicitFileWrite( path ) );
		return static_cast<idFile *>( loose ) && loose->Write( bytes, member.size ) == member.size && loose->Sync( );
	}

	bool Read( const productMember_t &member, idList<byte> &bytes ) {
		if ( file ) {
			file->Flush( );
		}
		const idStr path = file ? pending : ProductOSPath( member.path );
		idFileLocal in( fileSystem->OpenExplicitFileRead( path ) );
		if ( !static_cast<idFile *>( in ) ) {
			return false;
		}
		if ( file ) {
			return writer.Read( *static_cast<idFile *>( in ), member.path, bytes );
		}
		if ( in->Length( ) != member.size ) {
			return false;
		}
		bytes.SetNum( member.size );
		return in->Read( bytes.Ptr( ), member.size ) == member.size;
	}

	bool Finish( ) {
		if ( !file ) {
			return true;
		}
		const bool ok = writer.Finish( ) && file->Sync( );
		fileSystem->CloseFile( file );
		file = NULL;
		return ok;
	}
};

static bool VerifyProducts( const idStr &leaf, const idList<productMember_t> &members, int first, int end,
							idStr &hash ) {
	const idStr	  path = ProductOSPath( leaf + ".pending" );
	idFileLocal	  file( fileSystem->OpenExplicitFileRead( path ) );
	archiveView_t archive;
	if ( !static_cast<idFile *>( file ) || !archive.Open( path, file->Length( ) ) || archive.Count( ) != end - first ||
		 archive.DuplicateCount( ) ) {
		return false;
	}
	for ( int i = first; i < end; ++i ) {
		const productMember_t &member = members[ i ];
		const archiveEntry_t  *entry  = archive.Entry( i - first );
		idList<byte>		   bytes;
		if ( member.path != entry->name || entry->ordinal != i - first || entry->size != unsigned( member.size ) ||
			 entry->method != ( member.compress ? 8 : 0 ) || !archive.Read( i - first, bytes, member.size ) ) {
			return false;
		}
		char digest[ 65 ];
		HashSourceBytes( bytes, digest );
		if ( member.digest != digest ) {
			return false;
		}
	}
	return PublicationHash( path, hash ) && CacheHex( hash );
}

struct mediaProgress_t {
	unsigned started  = Sys_Milliseconds( );
	unsigned previous = started;
	uint64_t bytes	  = 0;

	void Advance( int done, int total, int size, const char *path ) {
		bytes += size;
		const unsigned now = Sys_Milliseconds( );
		if ( done == total || now - previous >= 1000 ) {
#ifdef JKX_SETUP
			jkxSetup::InstallProgress( done, total, path, bytes );
#endif
			common->Printf( "jkxQ3Convert: media %d/%d, %llu bytes written, %u ms, %s\n", done, total,
							static_cast<unsigned long long>( bytes ), now - started, path );
			previous = now;
		}
	}
};

static bool EmitMedia( mediaProgress_t &progress, assetSet_t &assets, const jobGraph_t &graph,
					   idList<productMember_t> &members, int first, int end, const char *pack ) {
	productSink_t sink;
	if ( !sink.Begin( pack ) ) {
		return false;
	}
	for ( int i = first; i < end; ++i ) {
		productMember_t &member = members[ i ];
		idFile_Memory	 data;
		if ( !RenderMedia( assets, graph.Job( member.index ), data ) || !sink.Write( member, data ) ) {
			common->Warning( "jkxQ3Convert: failed to emit %s", member.path.c_str( ) );
			return false;
		}
		progress.Advance( i + 1, members.Num( ), member.size, member.path );
		if ( i == first ) {
			// Validate read-after-write while the archive has no directory.
			idList<byte> readback;
			if ( !sink.Read( member, readback ) || readback.Num( ) != member.size ||
				 memcmp( readback.Ptr( ), data.GetDataPtr( ), member.size ) ) {
				common->Warning( "jkxQ3Convert: product readback failed for %s", member.path.c_str( ) );
				return false;
			}
		}
	}
	return sink.Finish( );
}
