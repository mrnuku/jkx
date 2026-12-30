// Copyright (C) 2026 JKX
// Keep scene-dependent declarations, attachments and geometry together.
// A derived map inherits its parent's outputs and owns only its map text.
static bool SceneCommand( sceneStore_t &store, const mapEntry_t &map, const char *base ) {
	idCmdArgs args;
	args.AppendArg( "jkxQ3Convert" );
	args.AppendArg( "scene" );
	args.AppendArg( idStr( "@" ) + map.id );
	args.AppendArg( "0" );
	args.AppendArg( map.id + 4 );
	args.AppendArg( base );
	if ( idStr::Cmp( args.Argv( args.Argc( ) - 1 ), base ) ) {
		return false;
	}
	if ( !idStr::Cmp( map.lighting, "grouped" ) ) {
		args.AppendArg( "trim-lights" );
		args.AppendArg( "8" );
		args.AppendArg( "64" );
		args.AppendArg( "surface-lights" );
		args.AppendArg( "group-points" );
	}
	args.AppendArg( "brush-world" );
	ConvertBspCommand( args );
	return store.Good( );
}

static bool GenerateScene( sceneStore_t &store, const mapEntry_t &map, const char *base, idStrList &paths,
						   bool recipe ) {
	const bool outcast	  = !idStr::Cmpn( map.id, "jk2/", 4 );
	const bool standalone = !idStr::Cmpn( map.options, "standalone_", 11 );
	{
		idFileOverlayScope capture( store );
		// A standalone runner scene needs the player, weapons and actor
		// declarations even in a worker with no loose development files.
		if ( recipe || standalone ) {
#ifdef JKX_SETUP
			assetSet_t			 assets;
			conversionContext_t &context = ConversionContext( );
			if ( context.recipe || !OpenSources( base, assets ) ) {
				return false;
			}
			context.recipeAcademy = context.output.academy;
			context.recipe		  = &context;
			const bool exported	  = ( !context.recipeAcademy || ExportPunchImpacts( assets ) ) &&
									jkxSetup::ExportRecipe( map.id, base, store );
			context.recipe		  = NULL;
			if ( !exported ) {
				return false;
			}
#else
			return false;
#endif
		} else if ( !SceneCommand( store, map, base ) ) {
			return false;
		}
	}
	if ( !store.Paths( paths ) ) {
		return false;
	}
	const idStr stem = idStr( "maps/" ) + map.id;
	if ( paths.FindIndex( stem + ".map" ) < 0 || paths.FindIndex( stem + ".entities.json" ) < 0 ||
		 paths.FindIndex( stem + ".sightgrid" ) < 0 || ( outcast && paths.FindIndex( stem + ".waypoints" ) < 0 ) ||
		 ( ( !outcast || standalone ) && paths.FindIndex( stem + ".script" ) < 0 ) ) {
		common->Warning( "jkxQ3Convert: missing required outputs for %s", map.id );
		return false;
	}
	return true;
}

static void BeginSceneFingerprint( idCrypto::SHA256Stream &stream, const char *owner, const idStr &settings,
								   int version ) {
	FingerprintText( stream, "jkx.scene.zip.v1" );
	FingerprintText( stream, owner );
	FingerprintText( stream, settings );
	FingerprintText( stream, va( "%d", version ) );
}

// Scene commands share an output store. Their dependency changes are known
// here, before spending time and scratch space on another compressed volume.
static bool MatchesScene( sceneStore_t &store, const idStrList &paths, const char *owner, const idStr &settings,
						  int version, const idStr &key ) {
	idCrypto::SHA256Stream stream;
	BeginSceneFingerprint( stream, owner, settings, version );
	idList<byte> bytes;
	for ( int i = 0; i < paths.Num( ); ++i ) {
		if ( !store.Fetch( paths[ i ], bytes ) ) {
			return false;
		}
		char digest[ 65 ];
		HashSourceBytes( bytes, digest );
		FingerprintText( stream, paths[ i ] );
		FingerprintText( stream, digest );
	}
	return FinishFingerprint( stream ) == key;
}

static bool StageOutputs( publication_t &transaction, productIndex_t &index, sceneStore_t &store,
						  const idStrList &paths, const idStr &leaf, const char *owner, const idStr &settings,
						  int version ) {
	if ( version && paths.Num( ) && !ConversionContext( ).productDirectory.IsEmpty( ) && index.keys.FindKey( leaf ) &&
		 !index.Damaged( leaf ) &&
		 MatchesScene( store, paths, owner, settings, version, index.keys.GetString( leaf ) ) ) {
		common->Printf( "jkxQ3Convert: reused verified %s\n", leaf.c_str( ) );
		return true;
	}
	if ( !version || !paths.Num( ) ||
		 ( !index.keys.FindKey( leaf ) &&
		   openq4::DurableStatusExact( ProductOSPath( leaf ) ) != openq4::DurableReadResult::Missing ) ||
		 !transaction.Reserve( leaf ) ) {
		common->Warning( "jkxQ3Convert: cannot reserve scene pack %s", leaf.c_str( ) );
		return false;
	}
	productSink_t sink;
	if ( !sink.Begin( leaf ) ) {
		return false;
	}
	idCrypto::SHA256Stream stream;
	BeginSceneFingerprint( stream, owner, settings, version );
	idList<productMember_t> members;
	members.SetNum( paths.Num( ) );
	const unsigned started = Sys_Milliseconds( );
	uint64_t	   total   = 0;
	for ( int i = 0; i < paths.Num( ); ++i ) {
		const idStr &path = paths[ i ];
		idList<byte> bytes;
		if ( idStr::CheckExtension( path, ".ibi" ) ) {
			common->Warning( "jkxQ3Convert: raw ICARUS input cannot be packaged: %s", path.c_str( ) );
			return false;
		}
		if ( !path.Cmpn( "jobs/", 5 ) || !path.Cmpn( "q3campaign/", 11 ) || idStr::CheckExtension( path, ".pending" ) ||
			 !store.Fetch( path, bytes ) ) {
			common->Warning( "jkxQ3Convert: unfinished scene member %s", path.c_str( ) );
			return false;
		}
		productMember_t &member = members[ i ];
		member.path				= path;
		member.compress			= !idStr::CheckExtension( path, ".jpg" ) && !idStr::CheckExtension( path, ".png" ) &&
								  !idStr::CheckExtension( path, ".roq" ) && !idStr::CheckExtension( path, ".wav" );
		const char	 *data		= bytes.Num( ) ? reinterpret_cast<const char *>( bytes.Ptr( ) ) : "";
		idFile_Memory content( path, data, bytes.Num( ) );
		if ( !sink.Write( member, content ) ) {
			common->Warning( "jkxQ3Convert: cannot pack %s", path.c_str( ) );
			return false;
		}
		FingerprintText( stream, path );
		FingerprintText( stream, member.digest );
		total += member.size;
		if ( ( i + 1 ) % 256 == 0 || i + 1 == paths.Num( ) ) {
#ifdef JKX_SETUP
			jkxSetup::InstallProgress( i + 1, paths.Num( ), leaf, total );
#endif
			common->Printf( "jkxQ3Convert: %s %d/%d, %llu bytes, %u ms\n", leaf.c_str( ), i + 1, paths.Num( ),
							static_cast<unsigned long long>( total ), unsigned( Sys_Milliseconds( ) ) - started );
		}
	}
	idStr hash;
	if ( !sink.Finish( ) || !VerifyProducts( leaf, members, 0, members.Num( ), hash ) ||
		 !index.AddProduct( transaction, leaf, FinishFingerprint( stream ), hash ) ) {
		common->Warning( "jkxQ3Convert: scene verification failed for %s", leaf.c_str( ) );
		return false;
	}
	index.consumers.SetInt( leaf, productIndex_t::Allowed( leaf ) );
	return true;
}

static bool StoreRuleReceipt( sceneStore_t &store, const mapEntry_t &map, bool installed = false ) {
	mapRules_t rules;
	if ( !ReadMapRules( map.id, rules ) ) {
		return false;
	}
	if ( installed ) {
		idStr digest;
		if ( !store.CompileDigest( map, digest ) ) {
			return false;
		}
		rules.manifest = idStr( "compile " ) + digest + "\n" + store.Record( map.id ) + rules.manifest;
	}
	return store.Store( idStr( "maps/" ) + map.id + ".rules.sha256",
						reinterpret_cast<const byte *>( rules.manifest.c_str( ) ), rules.manifest.Length( ), map.id );
}

static bool StageScene( publication_t &transaction, productIndex_t &index, sceneStore_t &store, const mapEntry_t &map,
						const idStrList &paths ) {
	idStr name = map.id;
	name.Replace( "/", "_" );
	idStrList members = paths;
	if ( !StoreRuleReceipt( store, map ) ) {
		return false;
	}
	members.Append( idStr( "maps/" ) + map.id + ".rules.sha256" );
	members.Sort( );
	return StageOutputs( transaction, index, store, members, "maps_" + name + ".pk4", map.id, SceneSettings( map ),
						 HandlerVersion( map.options ) );
}

// A variant consumes the exact parent map that will be published, including
// its converted material names.
static bool BuildDerivedScene( sceneStore_t &store, const mapEntry_t &derived ) {
	idList<byte> source;
	idStr		 variant;
	if ( !derived.derived || !store.Fetch( idStr( "maps/" ) + derived.source + ".map", source ) ||
		 !ApplyMapRules( derived.id, reinterpret_cast<const char *>( source.Ptr( ) ), source.Num( ), variant ) ) {
		common->Warning( "jkxQ3Convert: failed to derive %s from %s", derived.id, derived.source );
		return false;
	}
	return store.Store( idStr( "maps/" ) + derived.id + ".map", reinterpret_cast<const byte *>( variant.c_str( ) ),
						variant.Length( ), derived.id );
}

// Jobs can request the same sample through different declarations. Bind by
// input bytes and decoder, never by the consumer's choice of output name.
struct sceneMedia_t {
	idList<productMember_t> members;
	idDict					images;
	idDict					mp3;
	idDict					pcm;
	idDict					volumes;
	archiveView_t			archive;
	idStr					opened;
	int						hits   = 0;
	int						misses = 0;
	bool					failed = false;

	bool Read( const productMember_t &member, idList<byte> &bytes, uint64_t limit ) {
		if ( opened != member.owner ) {
			opened.Clear( );
			const char *path = volumes.GetString( member.owner );
			idFileLocal volume( fileSystem->OpenExplicitFileRead( path ) );
			if ( !static_cast<idFile *>( volume ) || !archive.Open( path, volume->Length( ) ) ) {
				common->Warning( "jkxQ3Convert: could not open media volume %s", path );
				return false;
			}
			opened = member.owner;
		}
		const int ordinal = archive.Find( member.path );
		if ( ordinal < 0 || !archive.Read( ordinal, bytes, limit ) || !bytes.Num( ) ) {
			return false;
		}
		if ( !member.digest.IsEmpty( ) ) {
			char digest[ 65 ];
			HashSourceBytes( bytes, digest );
			return member.digest == digest;
		}
		// The product index already verified the complete installed volume.
		return true;
	}
};

static bool ReuseSceneAudio( const idList<byte> &input, idFile &file, uint64_t limit, bool mp3, bool &found ) {
	found				= false;
	sceneMedia_t *media = activeConversion && activeConversion->recipe ? activeConversion->recipe->media : NULL;
	if ( !media ) {
		return false;
	}
	char digest[ 65 ];
	HashSourceBytes( input, digest );
	const int index = ( mp3 ? media->mp3 : media->pcm ).GetInt( digest, "-1" );
	if ( index < 0 ) {
		++media->misses;
		return false;
	}
	found						  = true;
	const productMember_t &member = media->members[ index ];
	idList<byte>		   wave;
	// The MP3 writer rewinds to patch the WAV header and leaves the cursor
	// immediately after it. Preserve this for seekable campaign consumers.
	if ( !media->Read( member, wave, limit ) || wave.Num( ) < 44 ||
		 file.Write( wave.Ptr( ), wave.Num( ) ) != wave.Num( ) || ( mp3 && file.Seek( 44, FS_SEEK_SET ) != 0 ) ) {
		media->failed = true;
		common->Warning( "jkxQ3Convert: could not reuse verified audio %s", member.path.c_str( ) );
		return false;
	}
	++media->hits;
	return true;
}

#include "Q3SceneReuse.inl"

#ifdef JKX_SETUP
// Image equality does not imply the same asset. Use the actual winning
// member (including extension fallback), then check its content.
static bool InstalledImage( const char *source, const idList<byte> &bytes, idStr &path ) {
	conversionContext_t &context = ConversionContext( );
	conversionContext_t &owner	 = context.recipe ? *context.recipe : context;
	sceneMedia_t		*media	 = owner.media;
	if ( !media || context.mods.Num( ) || outputNamespace.academy != owner.recipeAcademy ||
		 idStr::Cmp( outputNamespace.assets, owner.recipeAcademy ? "jk3" : "jk2" ) ) {
		return false;
	}
	const int index = media->images.GetInt( source, "-1" );
	if ( index < 0 ) {
		return false;
	}
	const productMember_t &member = media->members[ index ];
	char				   digest[ 65 ];
	HashSourceBytes( bytes, digest );
	if ( member.digest != digest ) {
		common->Warning( "jkxQ3Convert: different image source for %s, keeping local material copy", source );
		return false;
	}
	path = member.path;
	owner.installedImages.SetInt( path, index );
	owner.sceneBindings.SetInt( path, index + 1 );
	return true;
}

// Keep validation reads inside the active installation. Borrowed images
// never enter the spool's publication list or the current job's rollback.
static bool ReadInstalledImage( const char *path, idFile *&file ) {
	if ( !activeConversion || ( idStr::Icmpn( path, "textures/", 9 ) && idStr::Icmpn( path, "video/", 6 ) ) ) {
		return false;
	}
	conversionContext_t &owner = activeConversion->recipe ? *activeConversion->recipe : *activeConversion;
	sceneMedia_t		*media = owner.media;
	const int			 index = media ? owner.installedImages.GetInt( path, "-1" ) : -1;
	if ( index < 0 ) {
		return false;
	}
	idList<byte>   bytes;
	idFile_Memory *image = new idFile_Memory( path );
	if ( !media->Read( media->members[ index ], bytes, 64u * 1024u * 1024u ) ||
		 image->Write( bytes.Ptr( ), bytes.Num( ) ) != bytes.Num( ) ) {
		delete image;
		media->failed = true;
		file		  = NULL;
		common->Warning( "jkxQ3Convert: cannot read installed image %s", path );
	} else {
		image->MakeReadOnly( );
		file = image;
	}
	return true;
}

// Standalone exports still need loose WAVs. An installer command only
// binds the exact media member, without writing another copy to the spool.
static bool InstalledSound( const char *path, bool &found ) {
	found						 = false;
	conversionContext_t &context = ConversionContext( );
	conversionContext_t *parent	 = context.recipe;
	if ( !parent || !parent->media ) {
		return true;
	}
	sceneMedia_t &media = *parent->media;
	if ( !context.mods.Num( ) && context.output.academy == parent->recipeAcademy ) {
		for ( int i = 0; i < media.members.Num( ); ++i ) {
			const productMember_t &member = media.members[ i ];
			if ( !member.path.Cmp( path ) && media.volumes.FindKey( member.owner ) ) {
				parent->installedSounds.SetInt( path, i );
				parent->sceneBindings.SetInt( path, -i - 1 );
				found = true;
				return true;
			}
		}
	}
	media.failed = true;
	return false;
}

static bool StageInstallMedia( publication_t &transaction, productIndex_t &index, sceneMedia_t &media,
							   const char *title, assetSet_t &assets, idStrList &items ) {
	sourcePlan_t			plan( assets, title );
	idList<productMember_t> &members = media.members;
	idStrList				keys;
	mediaProgress_t			progress;
	int						changed;
	if ( !plan.BuildMedia( &items ) || !PlanMediaMembers( plan, members ) ||
		 !Fingerprints( plan.Graph( ), plan.Order( ), keys ) ||
		 !StageMedia( transaction, index, title, assets, plan.Graph( ), members, keys, progress, changed ) ) {
		common->Warning( "jkxQ3Convert: could not stage %s media (%s)", title, plan.Error( ) );
		return false;
	}
	for ( int i = 0; i < members.Num( ); ++i ) {
		const conversionJob_t &job = plan.Graph( ).Job( members[ i ].index );
		// Nested console commands have a fresh conversion context. Resolve
		// the transaction's physical volume here, before entering any of them.
		productMember_t &member = members[ i ];
		if ( !media.volumes.FindKey( member.owner ) ) {
			media.volumes.Set( member.owner,
							   ProductOSPath( member.owner + ( member.digest.IsEmpty( ) ? ".pk4" : ".pk4.pending" ) ) );
		}
		if ( job.handler == "decode_mp3" ) {
			media.mp3.SetInt( job.sourceDigest, i );
		} else if ( job.handler == "wave_pcm" ) {
			media.pcm.SetInt( job.sourceDigest, i );
		} else if ( job.settings == "copy" && ( job.handler == "jpeg" || job.handler == "png" || job.handler == "tga" ||
												job.handler == "roq" ) ) {
			// A verified reused volume skips EmitMedia. Copy products retain
			// their source digest in both the fresh and cached case.
			if ( !member.digest.IsEmpty( ) && member.digest != job.sourceDigest ) {
				return false;
			}
			member.digest = job.sourceDigest;
			media.images.SetInt( job.source, i );
		}
	}
	return true;
}

// A scene needs these files while generating declarations and scripts. Drop
// them from the scene only once the media owner proves byte identity.
static bool MatchInstallMedia( sceneStore_t &store, const char *title, const idList<productMember_t> &members ) {
	int			  matched = 0;
	archiveView_t archive;
	idStr		  opened;
	for ( int i = 0; i < members.Num( ); ++i ) {
		const productMember_t &member = members[ i ];
		if ( !store.HasOutput( member.path ) ) {
			continue;
		}
		idList<byte> bytes;
		if ( !store.Fetch( member.path, bytes ) ) {
			return false;
		}
		char digest[ 65 ];
		HashSourceBytes( bytes, digest );
		idStr expected = member.digest;
		if ( expected.IsEmpty( ) ) {
			// A reused volume did not pass through this job's writer.
			if ( opened != member.owner ) {
				const idStr path = ProductOSPath( member.owner + ".pk4" );
				idFileLocal file( fileSystem->OpenExplicitFileRead( path ) );
				if ( !static_cast<idFile *>( file ) || !archive.Open( path, file->Length( ) ) ) {
					return false;
				}
				opened = member.owner;
			}
			const int ordinal = archive.Find( member.path );
			if ( ordinal < 0 || !archive.Read( ordinal, bytes, bytes.Num( ) ) ) {
				return false;
			}
			char cached[ 65 ];
			HashSourceBytes( bytes, cached );
			expected = cached;
		}
		bool removed = false;
		if ( expected != digest || !store.Remove( member.path, removed ) || !removed ) {
			common->Warning( "jkxQ3Convert: conflicting campaign and media outputs for %s", member.path.c_str( ) );
			return false;
		}
		++matched;
	}
	common->Printf( "jkxQ3Convert: verified %d %s campaign members supplied by media packs\n", matched, title );
	return store.Good( );
}

static const char *const disintegrationImages[] = { "alpha_smoke2.tga", "black_smoke2.tga", "burn.tga",
													"whiteflare.jpg" };

// Older installations bundled four image copies with the shared declaration.
// Accept only the previous spelling of these bindings and the same retail bytes.
static bool PreviousDisintegration( archiveView_t &archive, const idList<byte> &current,
									const idList<byte> &existing ) {
	idStr previous;
	previous.Append( reinterpret_cast<const char *>( current.Ptr( ) ), current.Num( ) );
	for ( const char *file : disintegrationImages ) {
		const idStr			 source	 = idStr( "gfx/effects/" ) + file;
		const idStr			 oldPath = idStr( "textures/jk2/disruptor/" ) + file;
		const sharedAsset_t *asset	 = SharedEntry( source );
		const int			 ordinal = archive.Find( oldPath );
		idList<byte>		 image;
		if ( !asset || ordinal < 0 || !archive.Read( ordinal, image, asset->length ) || image.Num( ) != asset->length ||
			 previous.Replace( idStr( "textures/jkx/" ) + source, oldPath ) != 1 ) {
			return false;
		}
		char hash[ 65 ];
		HashSourceBytes( image, hash );
		if ( idStr::Cmp( hash, asset->hash ) ) {
			return false;
		}
	}
	return existing.Num( ) == previous.Length( ) && !memcmp( previous.c_str( ), existing.Ptr( ), existing.Num( ) );
}

// Both retail campaigns generate these same declarations and dependencies.
// Fixed membership keeps installation order and removal independent.
static bool StageCommonCampaign( publication_t &transaction, productIndex_t &index, sceneStore_t &store,
								 int consumer ) {
	// Either title must still be able to use this material after removing the other.
	for ( const char *file : disintegrationImages ) {
		if ( !ConversionContext( ).installedImages.FindKey( idStr( "textures/jkx/gfx/effects/" ) + file ) ) {
			common->Warning( "jkxQ3Convert: missing verified shared disintegration image %s", file );
			return false;
		}
	}
	static const char *const paths[] = { "effects/jk2/disruptor_death_smoke.fx", "materials/jk2/disintegration.mtr",
										 "materials/jk2/medium_explosion.mtr",	 "materials/jk2/probe_explosion.mtr",
										 "materials/jk2/ceiling_turret.mtr",	 "materials/jk2/goggles.mtr" };
	const char				*leaf	 = "assets_jkx3.pk4";
	const int				 prior	 = index.consumers.GetInt( leaf );
	idStrList				 commonPaths;
	for ( const char *path : paths ) {
		commonPaths.Append( path );
	}
	const int effects = commonPaths.Num( );
	for ( int i = 0; i < MOUNTED_GLOW_FRAMES; ++i ) {
		commonPaths.Append( ChairPhase( i ) );
	}
	// A damaged shared bank cannot supply comparison bytes. Regenerate it
	// from the selected retail source and check the recorded identity.
	bool publish = !( prior & ~consumer ) || index.Damaged( leaf );
	if ( !publish ) {
		const idStr	  fileName = ProductOSPath( leaf );
		idFileLocal	  file( fileSystem->OpenExplicitFileRead( fileName ) );
		archiveView_t archive;
		if ( !static_cast<idFile *>( file ) || !archive.Open( fileName, file->Length( ) ) || archive.Count( ) < 2 ) {
			return false;
		}
		// Earlier versions shipped the four effect stages in the game package.
		const bool legacy	  = archive.Find( paths[ 2 ] ) < 0;
		const bool phases	  = archive.Find( commonPaths[ effects ] ) >= 0;
		const int  priorCount = legacy ? 2 : phases ? commonPaths.Num( ) : effects;
		const bool upgrade	  = priorCount < commonPaths.Num( );
		for ( int i = 0; i < commonPaths.Num( ); ++i ) {
			const char *path = commonPaths[ i ];
			if ( i >= priorCount ) {
				if ( archive.Find( path ) >= 0 ) {
					return false;
				}
				continue;
			}
			idList<byte> bytes;
			idList<byte> existing;
			const int	 ordinal = archive.Find( path );
			if ( ordinal < 0 || !store.Fetch( path, bytes ) || !archive.Read( ordinal, existing, bytes.Num( ) ) ||
				 ( ( existing.Num( ) != bytes.Num( ) || memcmp( existing.Ptr( ), bytes.Ptr( ), bytes.Num( ) ) ) &&
				   ( idStr::Cmp( path, "materials/jk2/disintegration.mtr" ) ||
					 !PreviousDisintegration( archive, bytes, existing ) ) ) ) {
				common->Warning( "jkxQ3Convert: different shared campaign input for %s", path );
				return false;
			}
		}
		// Retire the previous images and shared audio only after both banks are local.
		publish = upgrade;
		if ( archive.Count( ) > priorCount ) {
			const char	 *other = consumer == 1 ? "jk3" : "jk2";
			const idStr	  path	= ProductOSPath( va( "assets_%s3.pk4", other ) );
			idFileLocal	  campaign( fileSystem->OpenExplicitFileRead( path ) );
			archiveView_t bank;
			if ( !static_cast<idFile *>( campaign ) || !bank.Open( path, campaign->Length( ) ) ) {
				return false;
			}
			publish = bank.Find( va( "sound/%s_saber_bounce.sndshd", other ) ) >= 0;
			if ( upgrade && !publish ) {
				common->Warning( "jkxQ3Convert: update both titles to migrate shared saber audio" );
				return false;
			}
		}
	}
	commonPaths.Sort( );
	if ( publish &&
		 !StageOutputs( transaction, index, store, commonPaths, leaf, "jkx", "common", commonBankVersion ) ) {
		return false;
	}
	index.consumers.SetInt( leaf, prior | consumer );
	for ( int i = 0; i < commonPaths.Num( ); ++i ) {
		bool removed = false;
		if ( !store.Remove( commonPaths[ i ], removed ) || !removed ) {
			return false;
		}
	}
	return true;
}

#include "Q3SceneLighting.inl"

// Bind a model's original surfaces once, before any map can choose a
// presentation or a pose. The scene overlay makes these prerequisites
// readable to every consumer, including scripted inventory and racks.
static bool ExportItemModels( const char *base, assetSet_t &assets, sceneStore_t &store, idStrList &items,
							  idStrList &products ) {
	mapScriptRunner_t pose = { };
	for ( int i = 0; i < 3; ++i ) {
		pose.placedScale[ i ] = 1.0f;
	}
	items.Sort( );
	const bspSettings_t	   &limits = ConversionContext( ).limits;
	uint64_t				work   = limits.maximumReferences;
	uint64_t				output = 512u * 1024u * 1024u;
	idList<boundItem_t>	   &bound  = ConversionContext( ).items;
	// All these MD3s use one winning archive set. Charge shader parsing
	// once, while keeping the resident index in each mesh's memory budget.
	shaderLibrary_t shaders;
	bound.SetNum( items.Num( ) );
	for ( int i = 0; i < items.Num( ); ++i ) {
		bound[ i ].member			   = items[ i ];
		if ( WeaponPickup( items[ i ] ) ) {
			shaders.Close( );
			idStrList owned;
			if ( ( limits.cancelled && limits.cancelled( limits.context ) ) ||
				 !BindWeaponPickup( base, assets, items[ i ], work, output, owned ) ) {
				common->Warning( "jkxQ3Convert: could not bind weapon pickup %s", items[ i ].c_str( ) );
				return false;
			}
			continue;
		}
		if ( !shaders.IsValid( ) ) {
			librarySettings_t options;
			options.shaders.limits					 = limits;
			options.shaders.limits.maximumReferences = work;
			if ( !shaders.Open( assets, options ) || shaders.Diagnostic( ).references > work ) {
				common->Warning( "jkxQ3Convert: cannot index retail model shaders" );
				return false;
			}
			work -= shaders.Diagnostic( ).references;
		}
		const placedMd3Export_t placed = { pose, assets, 0, work, output, bound[ i ].extents, &shaders };
		const int				expected = ConversionContext( ).animatedScenery.GetInt( items[ i ] );
		int						frames	 = 0;
		if ( ( limits.cancelled && limits.cancelled( limits.context ) ) ||
			 !ExportStaticMd3( base, items[ i ], NULL, NULL, NULL, &placed, true, expected ? &frames : NULL ) ||
			 frames != expected ) {
			common->Warning( "jkxQ3Convert: could not bind model %s", items[ i ].c_str( ) );
			return false;
		}
	}
	common->Printf( "jkxQ3Convert: bound %d retail models before scene export\n", items.Num( ) );
	return store.Paths( products, "" );
}

static bool StageItemModels( publication_t &transaction, productIndex_t &index, sceneStore_t &store, const char *title,
							 const idStrList &products ) {
	// MatchInstallMedia has already verified and removed base image duplicates.
	idStrList paths;
	for ( int i = 0; i < products.Num( ); ++i ) {
		if ( store.HasOutput( products[ i ] ) ) {
			paths.Append( products[ i ] );
		}
	}
	if ( !StageOutputs(
			 transaction, index, store, paths, idStr( "assets_" ) + title + "1.pk4", title, "items+chunks+scenery",
			 HandlerVersion( "md3" ) + HandlerVersion( "ghoul_mesh" ) + HandlerVersion( "material_stages" ) ) ) {
		return false;
	}
	for ( int i = 0; i < paths.Num( ); ++i ) {
		bool removed = false;
		if ( !store.Remove( paths[ i ], removed ) || !removed ) {
			return false;
		}
	}
	return true;
}

// The mech uses its own GLA. Match the named locomotion rates used by
// the standalone exporter while retaining the whole library for ICARUS.
static bool ExportInstalledGalakMech( const char *base, assetSet_t &assets, sceneStore_t &store ) {
	const char *mesh = "models/players/galak_mech/model.glm";
	const char *rig	 = "models/players/galak_mech/galak_mech.gla";
	ExportSkeletal( base, mesh, rig, "galak_mech", NULL, NULL, "models/players/galak_mech/model_default.skin", 0.0f,
					true );
	if ( !store.HasOutput( "models/jk2/galak_mech.md5mesh" ) || !store.HasOutput( "models/jk2/galak_mech.q3anims" ) ) {
		return false;
	}
	for ( const mechAlias_t &alias : mechAliases ) {
		const idStr stem = idStr( "galak_mech_" ) + alias.alias;
		ExportSkeletal( base, mesh, rig, stem, NULL, alias.clip, NULL, alias.speed );
		if ( !store.HasOutput( "models/jk2/" + stem + ".md5anim" ) ) {
			return false;
		}
	}
	return ExportGalakMech( assets ) && store.PromoteCampaign( false );
}

// Mount::Spawn reads the title's walker tags even for an unoccupied
// NPC_Droid_ATST. Resolve the rig and its clip library before the bindings.
static bool ExportInstalledVehicles( const char *base, assetSet_t &assets, sceneStore_t &store ) {
	if ( !outputNamespace.academy ) {
		ExportSkeletal( base, "models/players/atst/model.glm", "models/players/atst/atst.gla", "legacy_atst_default",
						NULL, NULL, "models/players/atst/model_default.skin", 0.0f, true );
		return store.HasOutput( "models/jk2/legacy_atst_default.md5mesh" ) && ExportLegacyWalker( assets ) &&
			   store.PromoteCampaign( false );
	}
	// Academy's configurable walker and its legacy counterpart share the
	// same model. Keep the .veh skin plan and the standalone jobs identical.
	const char *tasks[] = { "vehicle-plan", "vehicle-models", "vehicles", "vehicle-actors" };
	for ( const char *task : tasks ) {
		idCmdArgs args;
		args.AppendArg( "jkxQ3Convert" );
		args.AppendArg( "campaign-assets" );
		args.AppendArg( base );
		args.AppendArg( task );
		if ( !ExportAcademyCampaign( assets, args ) || !store.PromoteCampaign( false ) ||
			 ( !idStr::Cmp( task, "vehicle-plan" ) && !RunJobs( "jobs/vehicle-models.txt", base, &store ) ) ) {
			common->Warning( "jkxQ3Convert: could not export Academy %s", task );
			return false;
		}
	}
	// The profile audit is a standalone diagnostic, never a runtime asset.
	bool removed = false;
	return store.Remove( "jobs/vehicles.txt", removed ) && removed &&
		   store.HasOutput( "models/jk3/vehicle_atst_default.md5mesh" );
}

// Select the title's retail effects before any scene owns the output
// stream. Reuse the installed model table just like a scene command.
static bool ExportInstalledEffects( const char *base, assetSet_t &assets ) {
	conversionContext_t &parent = ConversionContext( );
	conversionContext_t	 job;
	job.limits = parent.limits;
	conversionScope_t scope( job );
	job.output.academy = parent.recipeAcademy;
	job.output.assets  = parent.recipeAcademy ? "jk3" : "jk2";
	uint64_t  work	   = job.limits.maximumReferences;
	uint64_t  output   = job.limits.memoryLimit;
	idStrList owned;
	if ( !ExportInstalledChunks( base, assets, work, output, owned ) ||
		 !ExportBoltCone( assets, false, work, output, owned ) ||
		 !ExportBoltCone( assets, true, work, output, owned ) ||
		 !ExportEmplaced( base, NULL, false, false, assets, work, output, owned ) ||
		 !ExportInstalledTurret( base, assets, work, output, owned ) ||
		 ( parent.recipeAcademy && !ExportEmplaced( base, NULL, true, false, assets, work, output, owned ) ) ||
		 ( parent.recipeAcademy && !ExportCampaignBreath( assets, work, output, owned ) ) ||
		 ( parent.recipeAcademy && !ExportCampaignBeasts( base, assets ) ) ||
		 !ExportLightCone( assets, true, work, output, owned ) ||
		 !ExportLightCone( assets, false, work, output, owned ) ) {
		common->Warning( "jkxQ3Convert: could not export %s campaign effects", job.output.assets );
		return false;
	}
	parent.campaignEffects = true;
	return true;
}

// Additional sealed BSPs use the same scene command as individual exports.
// The authored campaign recipes have already supplied the title's shared assets.
static bool ExportExperimentalScenes( sceneStore_t &store, const char *title, const char *base ) {
	idList<const mapEntry_t *> scenes;
	for ( int i = 0; i < MapCount( ); ++i ) {
		const mapEntry_t &map = MapEntry( i );
		if ( !idStr::Cmpn( map.id, title, 3 ) && !idStr::Cmp( map.status, "experimental" ) && !map.derived ) {
			scenes.Append( &map );
		}
	}
	for ( int i = 0; i < scenes.Num( ); ++i ) {
		const mapEntry_t &map = *scenes[ i ];
		jkxSetup::InstallProgress( i, scenes.Num( ), map.id, 0 );
		bool restored = false;
		if ( !store.SelectScene( map.id ) || !store.RestoreScene( map.options, restored ) ) {
			return false;
		}
		if ( !restored ) {
			conversionContext_t job;
			job.limits = ConversionContext( ).limits;
			const conversionScope_t		 scope( job );
			const outputNamespaceScope_t names( title );
			job.output.academy = job.recipe->recipeAcademy;
			if ( !SceneCommand( store, map, base ) || !store.PromoteCampaign( false ) ) {
				common->Warning( "jkxQ3Convert: could not export %s", map.id );
				return false;
			}
		}
		// Record after the child scope exits. The title owns the image and
		// audio bindings required to replay this scene on subsequent setups.
		if ( !restored && !store.RecordScene( ) ) {
			return false;
		}
		const idStr stem = idStr( "maps/" ) + map.id;
		if ( !store.HasOutput( stem + ".map" ) || !store.HasOutput( stem + ".entities.json" ) ||
			 !store.HasOutput( idStr( "materials/" ) + map.id + ".mtr" ) ) {
			common->Warning( "jkxQ3Convert: incomplete scene for %s", map.id );
			return false;
		}
	}
	return store.SelectScene( NULL );
}

#include "Q3SkyBank.inl"

// Snapshot the converter's uncompressed outputs before pack membership and
// compression can hide a missing script or declaration. Never mount this tree.
static bool CaptureCampaignLogic( sceneStore_t &store, const char *title ) {
	const idStr	 root	   = idStr( "products/logic/" ) + title;
	const idStr	 directory = fileSystem->RelativePathToOSPath( root, "fs_savepath" );
	SDL_PathInfo info;
	idStrList	 paths;
	if ( SDL_GetPathInfo( directory, &info ) || !store.Paths( paths ) ) {
		common->Warning( "jkxQ3Convert: logic capture requires a fresh directory: %s", directory.c_str( ) );
		return false;
	}
	int			 files = 0;
	idList<byte> bytes;
	for ( int i = 0; i < paths.Num( ); ++i ) {
		const idStr &path = paths[ i ];
		if ( !( ( !path.Cmpn( "maps/", 5 ) &&
				  ( idStr::CheckExtension( path, ".map" ) || idStr::CheckExtension( path, ".script" ) ) ) ||
				( !path.Cmpn( "scripts/", 8 ) && idStr::CheckExtension( path, ".script" ) ) ||
				( !path.Cmpn( "def/", 4 ) && idStr::CheckExtension( path, ".def" ) ) ) ) {
			continue;
		}
		if ( !store.Fetch( path, bytes ) ||
			 fileSystem->WriteFile( root + "/" + path, bytes.Num( ) ? static_cast<const void *>( bytes.Ptr( ) ) : "",
									bytes.Num( ), "fs_savepath" ) != bytes.Num( ) ) {
			common->Warning( "jkxQ3Convert: failed to capture %s", path.c_str( ) );
			return false;
		}
		++files;
	}
	common->Printf( "jkxQ3Convert: captured %d loose logic files in %s\n", files, directory.c_str( ) );
	return files > 0;
}

static bool PublishCampaign( publication_t &transaction, const char *title, const char *base, bool install ) {
	productIndex_t		 index;
	sceneStore_t		 store;
	assetSet_t			 assets;
	conversionContext_t &context = ConversionContext( );
	idStr				 scratch;
	if ( context.productDirectory.IsEmpty( ) ) {
		scratch =
			ProductOSPath( va( "jkx-scene-%llu.spool", static_cast<unsigned long long>( Sys_GetClockTicks( ) ) ) );
	} else {
		// The publication lease excludes other workers. Reclaim only the
		// installer's private scratch file after a cancelled or crashed run.
		scratch = fileSystem->RelativePathToOSPath( "install.spool", "fs_savepath" );
		if ( openq4::DurableStatusExact( scratch ) == openq4::DurableReadResult::Present &&
			 !openq4::DurableRemoveExact( scratch ) ) {
			return false;
		}
	}
	idStrList  archives;
	const bool installer = install && !context.productDirectory.IsEmpty( );
	if ( context.recipe || !index.Load( installer ) || !CheckMapDestination( index, title, install ) ||
		 !RetailArchives( base, context.output.academy, archives, true ) || !OpenSources( base, assets ) ||
		 !store.Begin( scratch ) ) {
		common->Warning( "jkxQ3Convert: check retail archives, product checksums and scratch access" );
		return false;
	}
	sceneMedia_t media;
	idStrList	 items;
	idStrList	 itemProducts;
	if ( install && ( !store.BeginReuse( base, archives, title, index ) ||
					  !StageInstallMedia( transaction, index, media, title, assets, items ) ) ) {
		return false;
	}
	{
		idFileOverlayScope capture( store );
		context.media		  = install ? &media : NULL;
		context.installedOutput = install ? &store : NULL;
		context.recipeAcademy = context.output.academy;
		if ( install && !ExportItemModels( base, assets, store, items, itemProducts ) ) {
			context.media = NULL;
			context.installedOutput = NULL;
			return false;
		}
		context.recipe		  = &context;
		const bool exported =
			( !install || ( ExportInstalledSkies( assets, store ) && CampaignLibrary( assets ).Export( assets, true ) &&
							ExportInstalledVehicles( base, assets, store ) &&
							( context.recipeAcademy || ExportInstalledGalakMech( base, assets, store ) ) &&
							ExportInstalledEffects( base, assets ) ) ) &&
			( !context.recipeAcademy || ExportPunchImpacts( assets ) ) &&
			jkxSetup::ExportCampaign( title, base, store ) &&
			( !install || ExportExperimentalScenes( store, title, base ) );
		store.CloseReuse( );
		context.recipe		  = NULL;
		context.media		  = NULL;
		context.installedOutput = NULL;
		media.archive.Close( );
		if ( install ) {
			common->Printf( "jkxQ3Convert: %s bound %d direct retail images\n", title,
							context.installedImages.GetNumKeyVals( ) );
			common->Printf( "jkxQ3Convert: %s bound %d direct retail samples\n", title,
							context.installedSounds.GetNumKeyVals( ) );
			common->Printf( "jkxQ3Convert: %s reused %d retail item bindings\n", title, context.itemUses );
			common->Printf( "jkxQ3Convert: %s reused %d retail chunk bindings\n", title, context.chunkUses );
			common->Printf( "jkxQ3Convert: %s reused %d retail scenery bindings\n", title, context.sceneryUses );
			common->Printf( "jkxQ3Convert: %s reused %d decoded samples, %d independent conversions\n", title,
							media.hits, media.misses );
		}
		if ( !exported || media.failed ) {
			return false;
		}
		for ( int i = 0; i < MapCount( ); ++i ) {
			const mapEntry_t &map = MapEntry( i );
			if ( idStr::Cmpn( map.id, title, 3 ) ||
				 !( install ? FindInstalledMap( map.id ) : FindMap( map.id, "sp", false ) ) ) {
				continue;
			}
			mapRules_t rules;
			if ( !ReadMapRules( map.id, rules ) ) {
				return false;
			}
			if ( rules.scene.GetBool( "fitLighting" ) && !FitSceneLighting( store, map, assets, base, install ) ) {
				common->Warning( "jkxQ3Convert: portal lighting fit failed for %s", map.id );
				return false;
			}
		}
	}
	if ( install && ( !MatchInstallMedia( store, title, media.members ) ||
					  !StageItemModels( transaction, index, store, title, itemProducts ) ||
					  !StageCommonCampaign( transaction, index, store, context.output.academy ? 2 : 1 ) ) ) {
		return false;
	}
	idStrList paths;
	idStr	  settings;
	for ( int i = 0; i < MapCount( ); ++i ) {
		const mapEntry_t &map = MapEntry( i );
		if ( idStr::Cmpn( map.id, title, 3 ) ||
			 !( install ? FindInstalledMap( map.id ) : FindMap( map.id, "sp", false ) ) ) {
			continue;
		}
		if ( ( map.derived && !BuildDerivedScene( store, map ) ) ||
			 !store.HasOutput( idStr( "maps/" ) + map.id + ".map" ) ) {
			return false;
		}
		if ( install && !StoreRuleReceipt( store, map, true ) ) {
			return false;
		}
		if ( !install && ( !store.Paths( paths, map.id ) || !StageScene( transaction, index, store, map, paths ) ) ) {
			return false;
		}
		const idStr recipe = SceneSettings( map );
		if ( recipe.IsEmpty( ) ) {
			return false;
		}
		settings += recipe + "\n";
		if ( install ) {
			settings += va( "%s %d\n", map.id, HandlerVersion( map.options ) );
		}
	}
	if ( context.captureLogic && !CaptureCampaignLogic( store, title ) ) {
		return false;
	}
	if ( install && ( !store.Paths( paths, NULL, sceneStore_t::group_t::MAPS ) ||
					  !StageOutputs( transaction, index, store, paths, idStr( "maps_" ) + title + ".pk4", title,
									 settings, mapBankVersion ) ) ) {
		return false;
	}
	const idStr leaf = idStr( "assets_" ) + title + "3.pk4";
	if ( install ) {
		const idStr compatibility = InstallationVersion( title );
		if ( !CacheHex( compatibility ) ) {
			return false;
		}
		index.compatibility.Set( title, compatibility );
	}
	return store.Paths( paths, "", install ? sceneStore_t::group_t::ASSETS : sceneStore_t::group_t::ORIGINAL ) &&
		   StageOutputs( transaction, index, store, paths, leaf, title, install ? idStr( title ) : settings,
						 CampaignVersion( title ) ) &&
		   CommitProducts( transaction, index );
}
#endif

static bool PublishSceneGroup( publication_t &transaction, const char *title, const mapEntry_t &map, const char *base,
							   bool recipe ) {
	productIndex_t index;
	if ( !index.Load( ) || !CheckMapDestination( index, title, false ) ) {
		common->Warning( "jkxQ3Convert: invalid installation records or modified package" );
		return false;
	}
	sceneStore_t store;
	idStrList	 paths;
	const idStr	 scratch =
		ProductOSPath( va( "jkx-scene-%llu.spool", static_cast<unsigned long long>( Sys_GetClockTicks( ) ) ) );
	if ( !store.Begin( scratch ) || !GenerateScene( store, map, base, paths, recipe ) ||
		 !StageScene( transaction, index, store, map, paths ) ) {
		return false;
	}
	for ( int i = 0; i < MapCount( ); ++i ) {
		const mapEntry_t &derived = MapEntry( i );
		if ( !derived.derived || idStr::Cmp( derived.source, map.id ) || !FindMap( derived.id, "sp", false ) ) {
			continue;
		}
		if ( !BuildDerivedScene( store, derived ) || !store.Paths( paths, derived.id ) ||
			 !StageScene( transaction, index, store, derived, paths ) ) {
			return false;
		}
	}
	return CommitProducts( transaction, index );
}

static bool ExportScenePack( const char *title, const char *id, const char *base, bool recipe, bool install = false ) {
	const mapEntry_t *map = id ? FindMap( id, "sp", false ) : NULL;
	if ( !cvarSystem->GetCVarBool( "jkx_worker" ) ||
		 ( id && ( !map || map->derived || idStr::Cmpn( map->id, title, 3 ) ) ) || !ValidateMapList( ) ) {
		common->Warning( "jkxQ3Convert: expected a playable source map for %s in an isolated worker", title );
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
#ifdef JKX_SETUP
		if ( !id && PublishCampaign( transaction, title, base, install ) ) {
			return true;
		}
#endif
		if ( map && PublishSceneGroup( transaction, title, *map, base, recipe ) ) {
			return true;
		}
		if ( *transaction.Error( ) ) {
			common->Warning( "jkxQ3Convert: %s", transaction.Error( ) );
		}
	}
	if ( !RecoverPublication( dir ) ) {
		common->Warning( "jkxQ3Convert: interrupted scene publication requires attention" );
	}
	return false;
}
