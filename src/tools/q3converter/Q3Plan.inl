// Copyright (C) 2026 JKX
// A job key identifies one logical product. A format owner can emit several
// physical files for it (e.g. geometry, declaration and skin for one mesh).
enum conversionTier_t {
	SETUP_TIER,
	LOAD_TIER,
	ENHANCE_TIER
};

static bool SetupModel( const char *member ) {
	return StaticRetailModel( member ) || WeaponPickup( member ) || SceneryModel( member );
}

static int ProductTier( const inventoryPlan_t &plan, const char *member ) {
	// The rigid pickup is a setup product. Its equipped animation library
	// remains a separate load-time dependency.
	if ( SetupModel( member ) ) {
		return SETUP_TIER;
	}
	return !strcmp( plan.type, "model" ) || !strcmp( plan.type, "animation" ) || !strcmp( plan.type, "skin" )
			   ? LOAD_TIER
			   : SETUP_TIER;
}

// Scope the shared manifest to the rule for this source. Adding an unrelated
// image must not invalidate every texture or every map that uses a texture.
static idStr SharingRule( const char *path ) {
	const sharedAsset_t *entry = SharedEntry( path );
	if ( !entry ) {
		return "";
	}
	return idStr( entry->kind ) + va( "/%d/", entry->length ) + entry->hash;
}

static bool BindProduct( jobGraph_t &graph, const char *title, const char *output, const char *digest,
						 const char *settings ) {
	const int index = graph.Find( output );
	if ( index < 0 ) {
		return false;
	}
	const conversionJob_t &job	 = graph.Job( index );
	const idStr			   owner = ProductOwner( title, job );
	if ( !HandlerVersion( job.handler ) || owner.IsEmpty( ) ) {
		common->Warning( "jkxQ3Convert: unknown handler or owner for %s (%s)", output, job.handler.c_str( ) );
		return false;
	}
	return graph.SetInputs( output, digest, settings, SharingRule( job.source ), owner );
}

static idStr SceneSettings( const mapEntry_t &map ) {
	mapRules_t rules;
	if ( !ReadMapRules( map.id, rules ) ) {
		return "";
	}
	return idStr( map.options ) + "/" + map.lighting + "/" + rules.digest;
}

// A compressed song can expand to several times its PK3 size. Scan the
// same frame boundaries as WriteDecodedMp3 without synthesizing samples.
// Decoder reservoir warmup can discard frames, so this is an upper bound.
static int MediaSizeBound( const char *handler, const idList<byte> &bytes ) {
	constexpr int audioLimit = 64 * 1024 * 1024;
	if ( !idStr::Cmp( handler, "wave_pcm" ) ) {
		return int( Min( uint64_t( audioLimit ), uint64_t( bytes.Num( ) ) * 2 + 44 ) );
	}
	if ( idStr::Cmp( handler, "decode_mp3" ) ) {
		return bytes.Num( );
	}
	int length = bytes.Num( );
	if ( length >= 128 && !memcmp( bytes.Ptr( ) + length - 128, "TAG", 3 ) ) {
		length -= 128;
	}
	mp3dec_t decoder;
	mp3dec_init( &decoder );
	int size = 44;
	for ( int offset = 0; offset < length; ) {
		mp3dec_frame_info_t frame = { };
		const int frames = mp3dec_decode_frame( &decoder, bytes.Ptr( ) + offset, length - offset, NULL, &frame );
		if ( frame.frame_bytes <= 0 || frame.frame_bytes > length - offset ) {
			break;
		}
		offset += frame.frame_bytes;
		if ( frames > 0 && frame.channels >= 1 && frame.channels <= 2 ) {
			size += frames * frame.channels * 2;
			if ( size >= audioLimit ) {
				return audioLimit;
			}
		}
	}
	return size;
}

class sourcePlan_t {
	assetSet_t	   &assets;
	idList<int>		mediaBounds;
	const char	   *title;
	jobGraph_t		graph;
	shaderLibrary_t library;
	idDict			sharedImages;
	idList<int>		ordered;

	idStr Key( const char *path ) const {
		return sharedImages.GetString( path, idStr( title ) + "/" + path );
	}

	// Copy candidates bypass the format exporter. Verify their actual
	// encoding here before allowing a consumer to depend on them.
	bool CheckPayload( const assetReference_t &ref, const inventoryPlan_t &plan, idList<byte> &bytes ) {
		const bspSettings_t &limits = ConversionContext( ).limits;
		uint64_t			 work	= limits.maximumReferences;
		if ( !strcmp( plan.type, "image" ) ) {
			materialSettings_t settings;
			settings.limits = limits;
			idList<byte> pixels;
			int			 width	   = 0;
			int			 height	   = 0;
			uint64_t	 peak	   = 0;
			uint64_t	 imageWork = 1024ull * 1024 * 1024;
			return assets.MemoryBytes( ) < limits.memoryLimit &&
				   ReadSourcePixels( assets, ref, limits.memoryLimit - assets.MemoryBytes( ), bytes, pixels, width,
									 height, work, peak, imageWork, settings ) &&
				   width > 0 && height > 0;
		}
		// Read one winner at a time through the archive CRC check. The
		// converter for a transform job must still validate its own format.
		if ( !assets.Read( ref, bytes ) || !bytes.Num( ) ) {
			return false;
		}
		if ( !strcmp( plan.disposition, "copy" ) ) {
			roqInfo_t info;
			return !strcmp( plan.reason, "roq" ) && InspectRoq( bytes, info, work );
		}
		return true;
	}

	struct modelBinding_t {
		idStr	  output;
		idStrList sources;
	};

	bool Discover( bool mediaOnly, idStrList *items = NULL ) {
		idList<modelBinding_t> bindings;
		const bspSettings_t &limits = ConversionContext( ).limits;
		int					   rejected = 0;
		for ( int i = 0; i < assets.Count( ); ++i ) {
			const archiveView_t *archive = assets.Archive( i );
			for ( int j = 0; j < archive->Count( ); ++j ) {
				if ( limits.cancelled && limits.cancelled( limits.context ) ) {
					return false;
				}
				const archiveEntry_t *entry = archive->Entry( j );
				assetReference_t	  winner;
				if ( !assets.Find( entry->name, winner ) ) {
					return false;
				}
				if ( winner.archive != i || winner.entry != j ) {
					continue;
				}
				const inventoryPlan_t plan = InventoryPlan( entry->name );
				if ( !strcmp( plan.disposition, "unsupported" ) ) {
					common->Warning( "jkxQ3Convert: unsupported %s (%s)", entry->name, plan.reason );
					continue;
				}
				if ( strcmp( plan.disposition, "copy" ) && strcmp( plan.disposition, "convert" ) ) {
					continue;
				}
				const bool scenery = SceneryModel( entry->name );
				if ( items && SetupModel( entry->name ) && !scenery ) {
					items->Append( entry->name );
				}
				if ( mediaOnly && !( items && scenery ) && strcmp( plan.disposition, "copy" ) &&
					 strcmp( plan.reason, "wave_pcm" ) && strcmp( plan.reason, "decode_mp3" ) ) {
					continue;
				}
				idList<byte> bytes;
				if ( !CheckPayload( winner, plan, bytes ) ) {
					common->Warning( "jkxQ3Convert: invalid %s payload %s", plan.reason, entry->name );
					if ( ++rejected >= 32 ) {
						return false;
					}
					continue;
				}
				bool supported = true;
				if ( scenery || ( !mediaOnly && !strcmp( plan.reason, "md3" ) && SetupModel( entry->name ) ) ) {
					int			   frames = 0;
					modelBinding_t binding;
					if ( !ModelDependencies( entry->name, bytes, frames, supported, binding.sources ) ) {
						common->Warning( "jkxQ3Convert: incomplete model dependencies for %s", entry->name );
						return false;
					}
					if ( items ) {
						if ( supported ) {
							if ( frames > 1 ) {
								ConversionContext( ).animatedScenery.SetInt( entry->name, frames );
							}
							items->Append( entry->name );
						}
						continue;
					}
					binding.output = Key( entry->name );
					bindings.Append( binding );
				}
				const bool image = !strcmp( plan.type, "image" );
				// Only unmodified base images can share by source identity.
				// Keep shader decisions, derived masks and model bindings local.
				const sharedAsset_t *candidate = image ? SharedEntry( entry->name ) : NULL;
				if ( candidate && !strcmp( candidate->kind, "image" ) ) {
					idStr		 shared;
					if ( SharedSource( entry->name, bytes, "image", shared ) ) {
						sharedImages.Set( entry->name, shared );
					}
				}
				const idStr key = Key( entry->name );
				char		digest[ 65 ];
				HashSourceBytes( bytes, digest );
				if ( !graph.Add( key, entry->name, plan.reason,
								 supported ? ProductTier( plan, entry->name ) : LOAD_TIER ) ||
					 !BindProduct( graph, title, key, digest, supported ? plan.disposition : "unsupported_shader" ) ) {
					return false;
				}
				if ( mediaOnly ) {
					const int index = graph.Find( key );
					if ( index < 0 ) {
						return false;
					}
					if ( mediaBounds.Num( ) <= index ) {
						mediaBounds.AssureSize( index + 1 );
					}
					mediaBounds[ index ] = MediaSizeBound( plan.reason, bytes );
				}
				if ( !mediaOnly && image && !idStr::Cmpn( entry->name, "textures/", 9 ) ) {
					const idStr enhanced = "pbr/" + key;
					if ( !graph.Add( enhanced, entry->name, "pbr", ENHANCE_TIER ) || !graph.Require( enhanced, key ) ||
						 !BindProduct( graph, title, enhanced, digest, "optional" ) ) {
						return false;
					}
				}
			}
		}
		// Only now are the canonical keys for shared image winners final.
		for ( int i = 0; i < bindings.Num( ); ++i ) {
			const modelBinding_t &binding = bindings[ i ];
			for ( int j = 0; j < binding.sources.Num( ); ++j ) {
				if ( !graph.Require( binding.output, Key( binding.sources[ j ] ) ) ) {
					return false;
				}
			}
		}
		return rejected == 0;
	}

	bool Material( const char *scene, const char *name, int index, sceneAlphaProof_t proof,
				   const sceneVertexLight_t &lighting ) {
		const libraryDefinition_t *definition = library.Definition( library.Find( name ) );
		if ( definition == NULL ) {
			assetReference_t image;
			if ( assets.Image( name, image ) ) {
				return image.builtin || graph.Require( scene, Key( image.name ) );
			}
			common->Warning( "jkxQ3Convert: unresolved BSP shader %s in %s", name, scene );
			return false;
		}
		const libraryFile_t *file	 = library.File( definition->file );
		const idStr			 binding = idStr( "material/" ) + scene + va( "/%d", index );
		const idStr			 shaderKey = Key( file->source.name );
		const int			 shaderJob = graph.Find( shaderKey );
		// Vertex alpha and brush tint come from the BSP. Include that input
		// without creating a circular dependency back to the scene export.
		const int sceneJob = graph.Find( scene );
		if ( shaderJob < 0 || sceneJob < 0 ) {
			return false;
		}
		const idStr bindingSettings = graph.Job( sceneJob ).sourceDigest + "/" + name;
		if ( !graph.Add( binding, file->source.name, "bind_shader", SETUP_TIER ) || !graph.Require( scene, binding ) ||
			 !graph.Require( binding, shaderKey ) ||
			 !BindProduct( graph, title, binding, graph.Job( shaderJob ).sourceDigest, bindingSettings ) ) {
			return false;
		}
		materialSettings_t settings;
		settings.academySky					   = outputNamespace.academy;
		settings.academyWater				   = outputNamespace.academy;
		settings.entityShaderClock			   = true;
		settings.assumeZeroEntityTextureOffset = true;
		settings.brushBlendWeights			   = true;
		settings.vertexAlphaIsOpaque		   = proof == SCENE_ALPHA_OPAQUE || proof == SCENE_RGBA_WHITE;
		settings.vertexColorIsWhite			   = proof == SCENE_RGBA_WHITE;
		settings.brushVertexLight			   = lighting.count ? lighting.rgb : NULL;
		materialDiagnostic_t diagnostic;
		materialPlan_t		 plan;
		if ( !PlanMaterial( file->view, definition->shader, settings, plan, diagnostic ) ) {
			common->Warning( "jkxQ3Convert: scene material binding required for %s (%d)\n", name,
							 int( diagnostic.error ) );
			return false;
		}
		idStrList images;
		if ( !CollectImages( name, plan, images ) ) {
			return false;
		}
		for ( int i = 0; i < images.Num( ); ++i ) {
			if ( !graph.Require( binding, Key( images[ i ] ) ) ) {
				return false;
			}
		}
		return true;
	}

	bool CollectImage( const char *path, bool video, const char *name, idStrList &images ) {
		assetReference_t image;
		if ( !( video ? assets.Find( path, image ) : assets.Image( path, image ) ) ) {
			common->Warning( "jkxQ3Convert: missing %s required by %s", path, name );
			return false;
		}
		if ( !image.builtin ) {
			images.AddUnique( image.name );
		}
		return true;
	}

	bool CollectImages( const char *name, const materialPlan_t &plan, idStrList &images ) {
		for ( int i = 0; i < plan.stages.Num( ); ++i ) {
			const materialStage_t &stage = plan.stages[ i ];
			for ( int frame = 0; frame < stage.frameCount; ++frame ) {
				if ( !CollectImage( stage.FrameImage( frame ), stage.video, name, images ) ) {
					return false;
				}
			}
		}
		if ( plan.mountedGlowImage[ 0 ] && !CollectImage( plan.mountedGlowImage, false, name, images ) ) {
			return false;
		}
		return !plan.nativeReflectionImage[ 0 ] || CollectImage( plan.nativeReflectionImage, false, name, images );
	}

	bool ModelDependencies( const char *source, const idList<byte> &bytes, int &frames, bool &supported,
							idStrList &sources ) {
		const bspSettings_t &limits = ConversionContext( ).limits;
		if ( !library.IsValid( ) && !library.Open( assets ) ) {
			return false;
		}
		bspSettings_t  decode = limits;
		const uint64_t held	  = library.MemoryBytes( ) + assets.MemoryBytes( ) + bytes.NumAllocated( );
		if ( held >= decode.memoryLimit ) {
			return false;
		}
		decode.memoryLimit -= size_t( held );
		idList<surfaceMesh_t> meshes;
		if ( !ReadStaticMd3( bytes.Ptr( ), bytes.Num( ), decode, meshes, SceneryModel( source ) ? &frames : NULL ) ) {
			return false;
		}
		materialSettings_t settings;
		settings.limits						   = decode;
		settings.academyWater				   = outputNamespace.academy;
		settings.entityShaderClock			   = true;
		settings.assumeZeroEntityTextureOffset = true;
		idStrList inspected;
		for ( int i = 0; i < meshes.Num( ); ++i ) {
			char normalized[ 512 ];
			if ( !archiveView_t::Normalize( meshes[ i ].shader.name, normalized ) ) {
				return false;
			}
			if ( inspected.FindIndex( normalized ) >= 0 ) {
				continue;
			}
			inspected.Append( normalized );
			const libraryDefinition_t *definition = library.Definition( library.FindModelShader( normalized ) );
			materialDiagnostic_t	   diagnostic;
			materialPlan_t			   plan;
			if ( definition ) {
				const libraryFile_t *file = library.File( definition->file );
				if ( !file ) {
					return false;
				}
				sources.AddUnique( file->source.name );
				if ( !PlanMaterial( file->view, definition->shader, settings, plan, diagnostic ) ) {
					// Keep unsupported scenery visible to the load planner. A scene
					// requiring this binding must still pass the normal strict exporter.
					if ( diagnostic.error != MATERIAL_UNSUPPORTED || !SceneryModel( source ) ) {
						return false;
					}
					common->Warning( "jkxQ3Convert: deferred %s, unsupported shader %s (%s line %d)", source,
									 normalized, file->source.name, diagnostic.line );
					supported = false;
					continue;
				}
			} else if ( !PlanImplicitMaterial( normalized, settings, plan, diagnostic ) ) {
				return false;
			}
			if ( !CollectImages( normalized, plan, sources ) ) {
				return false;
			}
		}
		return true;
	}

	bool Scene( const mapEntry_t &map, const char *mode, bool developer ) {
		const idStr settings = SceneSettings( map );
		if ( settings.IsEmpty( ) ) {
			return false;
		}
		const idStr scene	 = idStr( "maps/" ) + map.id + ".map";
		const idStr compiled = idStr( "maps/" ) + map.id + ".proc";
		if ( !graph.Add( scene, map.source, map.options, SETUP_TIER ) ||
			 !graph.Add( compiled, map.source, "dmap", LOAD_TIER ) || !graph.Require( compiled, scene ) ) {
			return false;
		}
		if ( map.derived ) {
			const mapEntry_t *parent = FindMap( map.source, mode, developer );
			char			  digest[ 65 ];
			HashSourceBytes( reinterpret_cast<const byte *>( map.source ), idStr::Length( map.source ), digest );
			return parent && Scene( *parent, mode, developer ) &&
				   BindProduct( graph, title, scene, digest, settings ) &&
				   BindProduct( graph, title, compiled, digest, settings ) &&
				   graph.Require( scene, idStr( "maps/" ) + parent->id + ".map" );
		}
		assetReference_t ref;
		idList<byte>	 bytes;
		bspView_t		 bsp;
		if ( !assets.Find( map.source, ref ) || !assets.Read( ref, bytes, 256u * 1024u * 1024u ) ||
			 !bsp.Open( bytes.Ptr( ), bytes.Num( ) ) ) {
			common->Warning( "jkxQ3Convert: missing or invalid BSP %s", map.source );
			return false;
		}
		char digest[ 65 ];
		HashSourceBytes( bytes, digest );
		if ( !BindProduct( graph, title, scene, digest, settings ) ||
			 !BindProduct( graph, title, compiled, digest, settings ) ) {
			return false;
		}
		if ( !library.IsValid( ) && !library.Open( assets ) ) {
			common->Warning( "jkxQ3Convert: cannot index shaders for %s", map.id );
			return false;
		}
		idList<int> used;
		used.AssureSize( bsp.RecordCount( LUMP_SHADERS ), 0 );
		for ( int i = 0; i < bsp.RecordCount( LUMP_SURFACES ); ++i ) {
			bspSurface_t surface;
			bspShader_t	 shader;
			if ( !bsp.ReadSurface( i, surface ) || !bsp.ReadShader( surface.shader, shader ) ) {
				return false;
			}
			if ( NeedsSceneMaterial( surface, shader ) ) {
				used[ surface.shader ] = 1;
			}
		}
		idList<sceneAlphaProof_t>  proof;
		idList<sceneVertexLight_t> lighting;
		uint64_t				   work = ConversionContext( ).limits.maximumReferences;
		if ( !VerifySceneVertexAlpha( bsp, used, work, proof, lighting ) ) {
			return false;
		}
		bool valid = true;
		for ( int i = 0; i < used.Num( ); ++i ) {
			bspShader_t shader;
			if ( used[ i ] &&
				 ( !bsp.ReadShader( i, shader ) || !Material( scene, shader.name, i, proof[ i ], lighting[ i ] ) ) ) {
				valid = false;
			}
		}
		return valid;
	}

public:
	sourcePlan_t( assetSet_t &input, const char *selected ) : assets( input ), title( selected ) {
	}

	// Resolve the complete PK3 graph without selecting or reading a BSP.
	// This is the same discovery pass used before attaching scene jobs.
	bool BuildAssets( ) {
		return Discover( false ) && graph.Resolve( ordered );
	}

	bool Build( const mapEntry_t *selected, const char *mode, bool developer ) {
		if ( !Discover( false ) ) {
			return false;
		}
		if ( selected ) {
			if ( !Scene( *selected, mode, developer ) ) {
				return false;
			}
		} else {
			for ( int i = 0; i < MapCount( ); ++i ) {
				const mapEntry_t &map = MapEntry( i );
				if ( !idStr::Cmpn( map.id, title, 3 ) && !strcmp( map.status, "playable" ) &&
					 !Scene( map, "sp", false ) ) {
					return false;
				}
			}
		}
		return graph.Resolve( ordered );
	}

	const char *Error( ) const {
		return graph.Error( );
	}

	int MediaBound( int index ) const {
		return mediaBounds[ index ];
	}

	bool BuildMedia( idStrList *items = NULL ) {
		return Discover( true, items ) && graph.Count( ) && graph.Resolve( ordered );
	}

	const jobGraph_t &Graph( ) const {
		return graph;
	}

	const idList<int> &Order( ) const {
		return ordered;
	}

	bool Write( idFile &file ) const {
		const char		*tiers[] = { "setup", "load", "background" };
		const idStrList &names	 = ConversionContext( ).index.Names( );
		idStr			 row	 = "tier\toutput\thandler\tsource\tarchive\tordinal\tdependencies\n";
		if ( file.Write( row.c_str( ), row.Length( ) ) != row.Length( ) ) {
			return false;
		}
		for ( int i = 0; i < ordered.Num( ); ++i ) {
			const conversionJob_t &job = graph.Job( ordered[ i ] );
			assetReference_t	   ref;
			const bool			   member = assets.Find( job.source, ref );
			sprintf( row, "%s\t%s\t%s\t%s\t%s\t%d", tiers[ job.tier ], job.output.c_str( ), job.handler.c_str( ),
					 job.source.c_str( ), member ? names[ ref.archive ].c_str( ) : "-",
					 member ? assets.Archive( ref.archive )->Entry( ref.entry )->ordinal : -1 );
			for ( int j = 0; j < job.dependencies.Num( ); ++j ) {
				row += "\t";
				row += job.dependencies[ j ];
			}
			row += "\n";
			if ( file.Write( row.c_str( ), row.Length( ) ) != row.Length( ) ) {
				return false;
			}
		}
		return true;
	}
};

static bool ExportPlan( const idCmdArgs &args, const char *title, int first ) {
	const int  count	 = args.Argc( ) - first;
	const bool developer = count == 5 && !idStr::Cmp( args.Argv( first + 4 ), "developer" );
	const bool assetsOnly = count == 3 && !idStr::Cmp( args.Argv( first + 2 ), "assets" );
	if ( !assetsOnly && ( !ValidateMapList( ) || ( count != 2 && count != 4 && !developer ) ) ) {
		common->Warning( "jkxQ3Convert --title <jk2|jk3> plan <base> [assets | <title/map> <mode> [developer]]" );
		return false;
	}
	const mapEntry_t *map  = NULL;
	const char		 *mode = args.Argv( first + 3 );
	if ( !assetsOnly && count > 2 ) {
		map = FindMap( args.Argv( first + 2 ), mode, developer );
		if ( !map || idStr::Cmpn( map->id, title, 3 ) ) {
			common->Warning( "jkxQ3Convert: unavailable map or mode for %s", title );
			return false;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( args.Argv( first + 1 ), assets ) ) {
		return false;
	}
	sourcePlan_t plan( assets, title );
	if ( !( assetsOnly ? plan.BuildAssets( ) : plan.Build( map, mode, developer ) ) ) {
		common->Warning( "jkxQ3Convert: failed to plan %s %s", title, plan.Error( ) );
		return false;
	}
	const idStr output	= idStr( "reports/" ) + title + ( assetsOnly ? "_asset_plan.tsv" : "_plan.tsv" );
	const idStr pending = output + ".pending";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
		return false;
	}
	bool success = false;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		if ( static_cast<idFile *>( file ) == NULL ) {
			return false;
		}
		success = plan.Write( *static_cast<idFile *>( file ) ) && file->Sync( );
	}
	if ( !success || !fileSystem->PromoteFile( pending, output ) ) {
		fileSystem->RemoveFileChecked( pending );
		return false;
	}
	common->Printf( "jkxQ3Convert: planned %s in %s\n", title, output.c_str( ) );
	return true;
}
