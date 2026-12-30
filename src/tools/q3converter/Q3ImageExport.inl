// Copyright (C) 2026 JKX
static bool ReadSourcePixels( assetSet_t &assets, const assetReference_t &reference, uint64_t available,
							  idList<unsigned char> &encoded, idList<byte> &pixels, int &width, int &height,
							  uint64_t &work, uint64_t &peak, uint64_t &imageWork,
							  const materialSettings_t &settings ) {
	encoded.Clear( );
	pixels.Clear( );
	const uint64_t limit = available < 64u * 1024u * 1024u ? available : 64u * 1024u * 1024u;
	if ( !assets.Read( reference, encoded, limit ) || assets.Diagnostic( ).references > work ) {
		common->Warning( "jkxQ3Convert: source image read failed or exceeded its work budget: %s", reference.name );
		return false;
	}
	work -= assets.Diagnostic( ).references;
	imageDecodeSettings_t limits;
	limits.memoryLimit = size_t( available );
	limits.maximumWork = imageWork;
	limits.cancelled   = settings.limits.cancelled;
	limits.context	   = settings.limits.context;
	imageDecodeDiagnostic_t diagnostic;
	const int				length	= int( strlen( reference.name ) );
	bool					decoded = false;
	if ( idStr::CheckExtension( reference.name, ".jpg" ) || idStr::CheckExtension( reference.name, ".jpeg" ) ) {
		decoded = R_DecodeJpegMemory( encoded.Ptr( ), encoded.Num( ), pixels, width, height, limits, diagnostic );
	} else if ( length >= 4 && idStr::Icmp( reference.name + length - 4, ".tga" ) == 0 ) {
		decoded = R_DecodeTgaMemory( encoded.Ptr( ), encoded.Num( ), pixels, width, height, limits, diagnostic );
	} else if ( idStr::CheckExtension( reference.name, ".png" ) ) {
		pngInfo_t info;
		if ( PNG_ReadInfo( encoded.Ptr( ), encoded.Num( ), info ) != PNG_OK ) {
			common->Warning( "jkxQ3Convert: invalid PNG header: %s", reference.name );
			return false;
		}
		// Include a joined IDAT stream, filter rows, interlace scratch and the RGBA output.
		const uint64_t count	= uint64_t( info.width ) * info.height;
		const uint64_t overhead = 2ull * encoded.Num( ) + 65536;
		if ( !count || count > imageWork || count > 0x7fffffffU / 4 || overhead > available ||
			 count > ( available - overhead ) / 20 || ( limits.cancelled && limits.cancelled( limits.context ) ) ) {
			common->Warning( "jkxQ3Convert: PNG cancelled or exceeds budget: %s", reference.name );
			return false;
		}
		imageWork -= count;
		peak = Max( peak, overhead + count * 20 );
		pixels.SetNum( int( count * 4 ) );
		if ( PNG_DecodeRGBA8( encoded.Ptr( ), encoded.Num( ), pixels.Ptr( ), pixels.Num( ), NULL ) != PNG_OK ) {
			common->Warning( "jkxQ3Convert: PNG decode failed: %s", reference.name );
			return false;
		}
		width  = info.width;
		height = info.height;
		return true;
	} else {
		common->Warning( "jkxQ3Convert: unsupported source image encoding: %s", reference.name );
		return false;
	}
	imageWork -= diagnostic.work;
	if ( diagnostic.peakWorkingBytes > peak ) {
		peak = diagnostic.peakWorkingBytes;
	}
	if ( !decoded ) {
		common->Warning( "jkxQ3Convert: source image decode failed (error %d): %s", int( diagnostic.error ),
						 reference.name );
	}
	return decoded;
}

static bool ExportEmissionMask( const char *base, const char *material, const char *output, const char *rampName = NULL,
								const float uv[ 2 ][ 3 ] = NULL ) {
	const emissionMaskSettings_t *profile = FindEmissionMaskSettings( material );
	char						  normalized[ 512 ];
	if ( profile == NULL || !archiveView_t::Normalize( output, normalized ) || strcmp( output, normalized ) != 0 ||
		 idStr::Cmpn( output, "textures/", 9 ) != 0 || !idStr( output ).CheckExtension( "tga" ) ||
		 fileSystem->ReadFile( output, NULL ) >= 0 ||
		 fileSystem->ReadFile( idStr( output ) + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: emission-mask requires a known profile and a new textures/*.tga output" );
		return false;
	}
	materialSettings_t	  settings;
	assetSet_t			  assets;
	assetReference_t	  reference;
	idList<unsigned char> encoded;
	idList<byte>		  pixels;
	int					  width		= 0;
	int					  height	= 0;
	uint64_t			  work		= settings.limits.maximumReferences;
	uint64_t			  imageWork = work;
	uint64_t			  peak		= 0;
	if ( !OpenSources( base, assets, settings.limits ) || assets.MemoryBytes( ) >= settings.limits.memoryLimit ||
		 !assets.Image( profile->sourceImage, reference ) ||
		 !ReadSourcePixels( assets, reference, settings.limits.memoryLimit - assets.MemoryBytes( ), encoded, pixels,
							width, height, work, peak, imageWork, settings ) ||
		 width <= 0 || height <= 0 || width > 65535 || height > 65535 ) {
		return false;
	}
	work					  = Min( work, imageWork );
	bspSettings_t  maskLimits = settings.limits;
	const uint64_t held		  = assets.MemoryBytes( ) + encoded.NumAllocated( );
	if ( held >= maskLimits.memoryLimit ) {
		return false;
	}
	maskLimits.memoryLimit -= size_t( held );
	if ( !GenerateEmissionMask( pixels, width, height, *profile, maskLimits, work ) ) {
		common->Warning( "jkxQ3Convert: emission mask generation failed or exhausted its budget" );
		return false;
	}
	if ( rampName != NULL ) {
		if ( !archiveView_t::Normalize( rampName, normalized ) || strcmp( rampName, normalized ) != 0 ||
			 !idStr( rampName ).CheckExtension( "tga" ) ) {
			return false;
		}
		idFileLocal input( fileSystem->OpenFileRead( rampName, false ) );
		if ( static_cast<idFile *>( input ) == NULL || input->Length( ) <= 0 || input->Length( ) > 64 * 1024 * 1024 ) {
			return false;
		}
		const uint64_t imageHeld = held + pixels.NumAllocated( ) + input->Length( );
		if ( imageHeld >= settings.limits.memoryLimit ) {
			return false;
		}
		idList<byte> encodedRamp;
		encodedRamp.SetNum( input->Length( ) );
		if ( input->Read( encodedRamp.Ptr( ), encodedRamp.Num( ) ) != encodedRamp.Num( ) ) {
			return false;
		}
		imageDecodeSettings_t decode;
		decode.memoryLimit = size_t( settings.limits.memoryLimit - imageHeld );
		decode.maximumWork = work;
		decode.cancelled   = settings.limits.cancelled;
		decode.context	   = settings.limits.context;
		imageDecodeDiagnostic_t diagnostic;
		idList<byte>			ramp;
		int						rampWidth  = 0;
		int						rampHeight = 0;
		if ( !R_DecodeTgaMemory( encodedRamp.Ptr( ), encodedRamp.Num( ), ramp, rampWidth, rampHeight, decode,
								 diagnostic ) ||
			 diagnostic.work > work ) {
			return false;
		}
		work -= diagnostic.work;
		if ( held + encodedRamp.NumAllocated( ) >= settings.limits.memoryLimit ) {
			return false;
		}
		maskLimits.memoryLimit = size_t( settings.limits.memoryLimit - held - encodedRamp.NumAllocated( ) );
		if ( !ComposeEmissionProjection( pixels, width, height, ramp, rampWidth, rampHeight, uv, maskLimits, work ) ) {
			return false;
		}
		pixels.Swap( ramp );
		width  = rampWidth;
		height = rampHeight;
	}
	byte header[ 18 ]	= { };
	header[ 2 ]			= 2;
	header[ 12 ]		= byte( width & 255 );
	header[ 13 ]		= byte( width >> 8 );
	header[ 14 ]		= byte( height & 255 );
	header[ 15 ]		= byte( height >> 8 );
	header[ 16 ]		= 32;
	header[ 17 ]		= 40;
	const idStr pending = idStr( output ) + ".pending";
	bool		success;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		success = static_cast<idFile *>( file ) != NULL && file->Write( header, sizeof( header ) ) == sizeof( header );
		// Grayscale RGB is also valid BGR; publish the whole image in one write.
		success = success && file->Write( pixels.Ptr( ), pixels.Num( ) ) == pixels.Num( );
		success = success && file->Sync( );
	}
	if ( !success || !fileSystem->PromoteFile( pending, output ) ) {
		fileSystem->RemoveFileChecked( pending );
		return false;
	}
	common->Printf(
		"jkxQ3Convert: emission mask %s: %dx%d, black <= %.3f, white >= %.3f, exponent %.3f, blur %.3f texels\n",
		output, width, height, profile->blackLevel, profile->whiteLevel, profile->exponent, profile->blurSigma );
	return true;
}

static bool ReadSkyImage( assetSet_t &assets, const assetReference_t &reference, uint64_t available,
						  idList<unsigned char> &encoded, idList<byte> &pixels, int &edge, uint64_t &work,
						  uint64_t &peak, uint64_t &imageWork, const materialSettings_t &settings ) {
	int width  = 0;
	int height = 0;
	if ( !ReadSourcePixels( assets, reference, available, encoded, pixels, width, height, work, peak, imageWork,
							settings ) ) {
		return false;
	}
	if ( width != height ) {
		common->Warning( "jkxQ3Convert: sky image is not square (%d x %d): %s", width, height, reference.name );
		return false;
	}
	edge = width;
	return true;
}

static bool WriteSquareTga( idFile &file, const byte *pixels, int edge, uint64_t &work, uint64_t &output,
							const materialSettings_t &settings ) {
	const uint64_t pixelCount = uint64_t( edge ) * uint64_t( edge );
	const uint64_t bytes	  = pixelCount * 4 + 18;
	if ( bytes > output || pixelCount > work ) {
		return false;
	}
	output -= bytes;
	work -= pixelCount;
	byte header[ 18 ] = { 0 };
	header[ 2 ]		  = 2;
	header[ 12 ]	  = byte( edge & 255 );
	header[ 13 ]	  = byte( edge >> 8 );
	header[ 14 ]	  = header[ 12 ];
	header[ 15 ]	  = header[ 13 ];
	header[ 16 ]	  = 32;
	header[ 17 ]	  = 40;
	if ( file.Write( header, sizeof( header ) ) != sizeof( header ) ) {
		return false;
	}
	idList<byte> row;
	row.SetNum( edge * 4 );
	for ( int y = 0; y < edge; ++y ) {
		if ( settings.limits.cancelled != NULL && settings.limits.cancelled( settings.limits.context ) ) {
			return false;
		}
		for ( int x = 0; x < edge; ++x ) {
			const byte *pixel = pixels + ( size_t( y ) * edge + x ) * 4;
			row[ x * 4 ]	  = pixel[ 2 ];
			row[ x * 4 + 1 ]  = pixel[ 1 ];
			row[ x * 4 + 2 ]  = pixel[ 0 ];
			row[ x * 4 + 3 ]  = pixel[ 3 ];
		}
		if ( file.Write( row.Ptr( ), row.Num( ) ) != row.Num( ) ) {
			return false;
		}
	}
	return file.Sync( );
}

// Native cube face orientation, in the same order as CF_NATIVE in R_LoadCubeImages.
static const char *const reflectionFaceNames[ 6 ] = { "px", "nx", "py", "ny", "pz", "nz" };

static bool ExportReflectionCube( assetSet_t &assets, const materialPlan_t &plan, const idStr &cubeRoot,
								  uint64_t imageLimit, int &created, uint64_t &work, uint64_t &output,
								  uint64_t &imageWork, const materialSettings_t &settings ) {
	constexpr int	   edge		   = 256;
	constexpr uint64_t facePixels  = edge * edge;
	constexpr uint64_t bufferBytes = facePixels * 4 + edge * 4;
	if ( imageLimit <= bufferBytes || imageWork < facePixels * 12 ) {
		return false;
	}
	assetReference_t reference;
	idList<byte>	 pixels;
	int				 width	= 0;
	int				 height = 0;
	uint64_t		 peak	= 0;
	{
		idList<byte> encoded;
		if ( !assets.Image( plan.nativeReflectionImage, reference ) || reference.builtin ||
			 !ReadSourcePixels( assets, reference, imageLimit - bufferBytes, encoded, pixels, width, height, work, peak,
								imageWork, settings ) ||
			 width <= 0 || height <= 0 || imageWork < facePixels * 12 ) {
			return false;
		}
	}
	const idVec3 centers[ 6 ] = { idVec3( 1, 0, 0 ),  idVec3( -1, 0, 0 ), idVec3( 0, 1, 0 ),
								  idVec3( 0, -1, 0 ), idVec3( 0, 0, 1 ),  idVec3( 0, 0, -1 ) };
	const idVec3 sAxes[ 6 ]	  = { idVec3( 0, 0, -1 ), idVec3( 0, 0, 1 ), idVec3( 1, 0, 0 ),
								  idVec3( 1, 0, 0 ),  idVec3( 1, 0, 0 ), idVec3( -1, 0, 0 ) };
	const idVec3 tAxes[ 6 ]	  = { idVec3( 0, -1, 0 ), idVec3( 0, -1, 0 ), idVec3( 0, 0, 1 ),
								  idVec3( 0, 0, -1 ), idVec3( 0, -1, 0 ), idVec3( 0, -1, 0 ) };
	idList<byte> facePixelsRgba;
	facePixelsRgba.SetNum( edge * edge * 4 );
	const bool scaledOverlay =
		plan.nativeReflectionStage > 0 && ( plan.reflectionScale[ 0 ] != 1 || plan.reflectionScale[ 1 ] != 1 );
	for ( int face = 0; face < 6; ++face ) {
		imageWork -= facePixels;
		for ( int y = 0; y < edge; ++y ) {
			if ( settings.limits.cancelled != NULL && settings.limits.cancelled( settings.limits.context ) ) {
				return false;
			}
			const float t = ( 2.0f * y + 1.0f ) / edge - 1.0f;
			for ( int x = 0; x < edge; ++x ) {
				const float s		  = ( 2.0f * x + 1.0f ) / edge - 1.0f;
				idVec3		direction = centers[ face ] + sAxes[ face ] * s + tAxes[ face ] * t;
				direction.Normalize( );
				// Apply tcMod scale to Raven's environment coordinates before wrapping the source image.
				int u, v;
				if ( plan.nativeReflectionStage == 0 || scaledOverlay ) {
					const float sCoord = ( 0.5f + 0.5f * direction.y ) * plan.reflectionScale[ 0 ];
					const float tCoord = ( 0.5f - 0.5f * direction.z ) * plan.reflectionScale[ 1 ];
					u				   = int( ( sCoord - idMath::Floor( sCoord ) ) * width ) % width;
					v				   = int( ( tCoord - idMath::Floor( tCoord ) ) * height ) % height;
				} else {
					u = int( ( 1.0f + 0.5f * direction.x ) * width ) % width;
					v = int( ( 1.0f + 0.5f * direction.y ) * height ) % height;
				}
				const byte *source = pixels.Ptr( ) + ( v * width + u ) * 4;
				byte	   *dest   = facePixelsRgba.Ptr( ) + ( y * edge + x ) * 4;
				const float gain =
					plan.nativeReflectionGain * ( plan.nativeReflectionAlpha ? source[ 3 ] / 255.0f : 1.0f );
				for ( int channel = 0; channel < 3; ++channel ) {
					dest[ channel ] = byte( source[ channel ] * gain + 0.5f );
				}
				dest[ 3 ] = 255;
			}
		}
		const idStr pending = cubeRoot + "_" + reflectionFaceNames[ face ] + ".tga.pending";
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		if ( static_cast<idFile *>( file ) == NULL ) {
			return false;
		}
		++created;
		if ( !WriteSquareTga( *static_cast<idFile *>( file ), facePixelsRgba.Ptr( ), edge, imageWork, output,
							  settings ) ) {
			return false;
		}
	}
	return true;
}

// Face projection belongs to the source sky, independent of the scene
// selecting it. Keep the six paths in the native camera-cube order.
static bool SkyPaths( const idStr &cube, idStr *paths ) {
	for ( int i = 0; i < 6; ++i ) {
		paths[ i ] = cube + "_" + NativeSkyFaceName( i ) + ".tga";
		if ( paths[ i ].Length( ) >= 512 ) {
			return false;
		}
	}
	return true;
}

static bool PrepareSkyFaces( assetSet_t &assets, const char *skyBox, const idStr *paths, uint64_t held, uint64_t &work,
							 uint64_t &output, uint64_t &imageWork, const materialSettings_t &settings, int &created,
							 idStr &report ) {
	const uint64_t budget = settings.limits.memoryLimit;
	if ( held >= budget ) {
		return false;
	}
	assetReference_t references[ 6 ];
	int				 sizes[ 6 ];
	char			 hashes[ 6 ][ 65 ];
	bool			 fallback[ 6 ] = { false };
	int					  edge = 0;
	uint64_t			  peak = 0;
	idList<unsigned char> encoded;
	idList<byte>		  pixels;
	for ( int face = 0; face < 6; ++face ) {
		const idStr requested = idStr( skyBox ) + "_" + SourceSkyFaceName( face );
		if ( !assets.Image( requested, references[ face ] ) || references[ face ].builtin ) {
			if ( face == 0 ) {
				common->Warning( "jkxQ3Convert: missing first sky face: %s", requested.c_str( ) );
				return false;
			}
			references[ face ] = references[ face - 1 ];
			fallback[ face ]   = true;
		}
		if ( !ReadSkyImage( assets, references[ face ], budget - held, encoded, pixels, sizes[ face ], work, peak,
							imageWork, settings ) ) {
			return false;
		}
		HashSourceBytes( encoded, hashes[ face ] );
		if ( sizes[ face ] > edge ) {
			edge = sizes[ face ];
		}
	}
	encoded.Clear( );
	pixels.Clear( );
	bool  success  = true;
	report		   = "{\n\"version\":1,\"projection\":\"native-camera-cube\",\"edge\":";
	report += va( "%d,\"faces\":[\n", edge );
	for ( int face = 0; face < 6 && success; ++face ) {
		int currentEdge = 0;
		if ( !ReadSkyImage( assets, references[ face ], budget - held, encoded, pixels, currentEdge, work, peak,
							imageWork, settings ) ) {
			success = false;
			break;
		}
		char hash[ 65 ];
		HashSourceBytes( encoded, hash );
		if ( strcmp( hash, hashes[ face ] ) != 0 || currentEdge != sizes[ face ] ) {
			common->Warning( "jkxQ3Convert: source sky image changed during export" );
			success = false;
			break;
		}
		byte	   *resized = NULL;
		const byte *image	= pixels.Ptr( );
		if ( currentEdge != edge ) {
			const uint64_t targetBytes = uint64_t( edge ) * edge * 4;
			const uint64_t preparation = held + encoded.NumAllocated( ) + pixels.NumAllocated( ) + targetBytes + 65536;
			if ( preparation > budget || targetBytes > imageWork ) {
				success = false;
				break;
			}
			imageWork -= targetBytes;
			if ( preparation - held > peak ) {
				peak = preparation - held;
			}
			resized = R_ResampleTexture( pixels.Ptr( ), currentEdge, currentEdge, edge, edge );
			if ( resized == NULL ) {
				success = false;
				break;
			}
			image = resized;
		}
		{
			idFileLocal file( fileSystem->OpenFileWrite( paths[ face ] + ".pending" ) );
			if ( static_cast<idFile *>( file ) == NULL ) {
				success = false;
			} else {
				++created;
				success = WriteSquareTga( *static_cast<idFile *>( file ), image, edge, imageWork, output, settings );
			}
		}
		if ( resized != NULL ) {
			R_StaticFree( resized );
		}
	}
	for ( int face = 0; face < 6 && success; ++face ) {
		if ( face != 0 ) {
			report += ",\n";
		}
		report += "{\"source\":\"";
		report += references[ face ].name;
		report += "\",\"sha256\":\"";
		report += hashes[ face ];
		report += "\",\"native\":\"";
		report += paths[ face ];
		report += va( "\",\"sourceEdge\":%d,\"fallback\":%s}", sizes[ face ], fallback[ face ] ? "true" : "false" );
	}
	encoded.Clear( );
	pixels.Clear( );
	report += va( "\n],\"peakWorkingBytes\":%llu}\n", static_cast<unsigned long long>( peak + held ) );
	return success;
}

#ifdef JKX_SETUP
static bool ExportInstalledSkyCube( assetSet_t &assets, const char *skyBox, idStr &cube ) {
	const materialSettings_t settings;
	cube = RetailImagePath( skyBox ) + "/sky";
	idStr paths[ 6 ];
	if ( !SkyPaths( cube, paths ) ) {
		return false;
	}
	for ( int i = 0; i < 6; ++i ) {
		if ( fileSystem->ReadFile( paths[ i ], NULL ) >= 0 ||
			 fileSystem->ReadFile( paths[ i ] + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: conflicting installed sky face %s", paths[ i ].c_str( ) );
			return false;
		}
	}
	uint64_t work	   = settings.limits.maximumReferences;
	uint64_t output	   = settings.limits.memoryLimit;
	uint64_t imageWork = output;
	int		 created   = 0;
	idStr	 report;
	if ( !PrepareSkyFaces( assets, skyBox, paths, assets.MemoryBytes( ) + 262144, work, output, imageWork, settings,
						   created, report ) ) {
		return false;
	}
	// The package transaction owns these files. Failed exports discard its entire spool.
	for ( int i = 0; i < 6; ++i ) {
		if ( !fileSystem->PromoteFile( paths[ i ] + ".pending", paths[ i ] ) ) {
			return false;
		}
	}
	ConversionContext( ).skyReports.Set( cube, report );
	return true;
}
#endif

static bool ExportSkyMaterial( assetSet_t &assets, const shaderView_t &source, const idList<unsigned char> &shaderBytes,
							   const materialPlan_t &plan, uint64_t otherHeld, const char *stem, idStr &nativeName,
							   idList<idStr> &owned, uint64_t &work, uint64_t &output, uint64_t &imageWork,
							   const materialSettings_t &settings ) {
	const uint64_t budget = materialSettings_t( ).limits.memoryLimit;
	const uint64_t held	  = assets.MemoryBytes( ) + otherHeld + source.MemoryBytes( ) + shaderBytes.NumAllocated( ) +
							uint64_t( owned.Num( ) + 16 ) * 1024 + 262144;
	if ( held >= budget ) {
		common->Warning( "jkxQ3Convert: sky metadata exceeds the working-memory budget" );
		return false;
	}
	idStr paths[ 10 ];
	idStr cube = outputNamespace.Assets( "textures" ) + stem + "/sky";
	idStr report;
	int	  first = 0;
	if ( InstalledMaterialOutput( assets ) ) {
		conversionContext_t		  &ctx	 = ConversionContext( );
		const conversionContext_t &owner = ctx.recipe ? *ctx.recipe : ctx;
		cube							 = owner.skySources.GetString( plan.skyBox );
		if ( !cube.IsEmpty( ) ) {
			report = owner.skyReports.GetString( cube );
		}
		if ( cube.IsEmpty( ) || report.IsEmpty( ) ) {
			common->Warning( "jkxQ3Convert: missing installed sky %s for %s", plan.skyBox, stem );
			return false;
		}
		first = 6;
	}
	if ( !SkyPaths( cube, paths ) ) {
		return false;
	}
	nativeName = outputNamespace.Assets( "textures" ) + stem + "/material";
	paths[ 6 ] = outputNamespace.Assets( "source" ) + stem + ".shader";
	paths[ 7 ] = outputNamespace.Assets( "source" ) + stem + ".sky.json";
	paths[ 8 ] = outputNamespace.Assets( "materials" ) + stem + ".mtr";
	for ( int i = first; i < 9; ++i ) {
		if ( fileSystem->ReadFile( paths[ i ], NULL ) >= 0 ||
			 fileSystem->ReadFile( paths[ i ] + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: sky output already exists: %s", paths[ i ].c_str( ) );
			return false;
		}
	}
	int	 created  = first;
	int	 promoted = first;
	bool success  = first || PrepareSkyFaces( assets, plan.skyBox, paths, held, work, output, imageWork, settings,
											  created, report );
	idList<unsigned char> encoded;
	idList<byte>		  pixels;
	uint64_t			  peak = 0;
	// Keep the cloud layer independent from the camera cube. The view and
	// time both affect its coordinates, including when several skies reuse a cube.
	int outputCount = 9;
	if ( success && plan.stages.Num( ) ) {
		assetReference_t cloud;
		int				 width, height;
		success = assets.Image( plan.stages[ 0 ].image, cloud ) && !cloud.builtin &&
				  ReadSourcePixels( assets, cloud, budget - held, encoded, pixels, width, height, work, peak, imageWork,
									settings );
		if ( success ) {
			bool borrowed = false;
#ifdef JKX_SETUP
			borrowed = InstalledImage( cloud.name, encoded, paths[ 9 ] );
#endif
			if ( !borrowed ) {
				idStr extension;
				idStr( cloud.name ).ExtractFileExtension( extension );
				paths[ 9 ] = outputNamespace.Assets( "textures" ) + stem + "/cloud." + extension;
				success	   = fileSystem->ReadFile( paths[ 9 ], NULL ) < 0 &&
							 fileSystem->ReadFile( paths[ 9 ] + ".pending", NULL ) < 0;
				++outputCount;
			}
		}
		if ( !success ) {
			common->Warning( "jkxQ3Convert: cannot export sky cloud layer %s", plan.stages[ 0 ].image );
		}
	}
	for ( int i = 6; i < outputCount && success; ++i ) {
		idFileLocal file( fileSystem->OpenFileWrite( paths[ i ] + ".pending" ) );
		if ( static_cast<idFile *>( file ) == NULL ) {
			success = false;
			break;
		}
		++created;
		if ( i == 8 ) {
			const char *resolved[ 7 ];
			for ( int face = 0; face < 6; ++face ) {
				resolved[ face ] = paths[ face ].c_str( );
			}
			resolved[ 6 ]					 = paths[ 9 ].c_str( );
			materialSettings_t writing		 = settings;
			writing.limits.maximumReferences = work;
			writing.outputLimit				 = output < writing.outputLimit ? output : writing.outputLimit;
			materialDiagnostic_t diagnostic;
			success = WriteMaterial( source, plan, nativeName, resolved, 6 + plan.stages.Num( ),
									 *static_cast<idFile *>( file ), writing, diagnostic ) &&
					  file->Sync( );
			work -= diagnostic.references;
			output -= diagnostic.bytesWritten;
		} else if ( i == 9 ) {
			success = uint64_t( encoded.Num( ) ) <= output &&
					  file->Write( encoded.Ptr( ), encoded.Num( ) ) == encoded.Num( ) && file->Sync( );
			if ( success ) {
				output -= encoded.Num( );
			}
		} else {
			const shaderRecord_t *record = source.Shader( plan.sourceShader );
			const void			 *data =
				i == 6 ? static_cast<const void *>( shaderBytes.Ptr( ) + record->offset ) : report.c_str( );
			const int length = i == 6 ? record->length : report.Length( );
			success			 = uint64_t( length ) <= output && file->Write( data, length ) == length && file->Sync( );
			if ( success ) {
				output -= uint64_t( length );
			}
		}
	}
	for ( int i = first; i < outputCount && success; ++i ) {
		success = fileSystem->PromoteFile( paths[ i ] + ".pending", paths[ i ] );
		if ( success ) {
			++promoted;
		}
	}
	if ( success ) {
		const idMaterial *native = DeclManager_RegisterFile( paths[ 8 ], DECL_MATERIAL )
									   ? declManager->FindMaterial( nativeName, false )
									   : NULL;
		success = native != NULL && !native->TestMaterialFlag( MF_DEFAULTED ) && native->TestMaterialFlag( MF_SKY ) &&
				  native->Coverage( ) == MC_OPAQUE && native->GetNumStages( ) == 1 + plan.stages.Num( ) &&
				  idStr::Icmp( native->GetFileName( ), paths[ 8 ] ) == 0;
	}
	if ( !success ) {
		for ( int i = first; i < created; ++i ) {
			fileSystem->RemoveFileChecked( paths[ i ] + ".pending" );
		}
		for ( int i = first; i < promoted; ++i ) {
			fileSystem->RemoveFileChecked( paths[ i ] );
		}
		common->Warning( "jkxQ3Convert: sky export failed; owned incomplete outputs removed" );
		return false;
	}
	for ( int i = first; i < outputCount; ++i ) {
		owned.Append( paths[ i ] );
	}
	common->Printf( "jkxQ3Convert: generated native sky material %s (cube %s)\n", nativeName.c_str( ), cube.c_str( ) );
	return true;
}

static const uint64_t MAX_ROQ_BYTES = 32u * 1024u * 1024u;

struct roqInfo_t {
	unsigned int width		 = 0;
	unsigned int height		 = 0;
	unsigned int rate		 = 0;
	int			 frames		 = 0;
	int			 audioChunks = 0;
	int			 offset		 = 0;
};

static unsigned int RoqU16( const unsigned char *bytes ) {
	return unsigned( bytes[ 0 ] ) | unsigned( bytes[ 1 ] ) << 8;
}

static bool InspectRoq( const idList<unsigned char> &bytes, roqInfo_t &info, uint64_t &work ) {
	info = roqInfo_t( );
	if ( bytes.Num( ) < 8 || uint64_t( bytes.Num( ) ) > MAX_ROQ_BYTES ) {
		return false;
	}
	const unsigned char *data = bytes.Ptr( );
	info.rate				  = RoqU16( data + 6 );
	if ( RoqU16( data ) != 0x1084 || RoqU16( data + 2 ) != 0xffff || RoqU16( data + 4 ) != 0xffff || info.rate == 0 ||
		 info.rate > 120 ) {
		return false;
	}
	info.offset = 8;
	while ( info.offset < bytes.Num( ) ) {
		if ( work == 0 || bytes.Num( ) - info.offset < 8 ) {
			break;
		}
		--work;
		const unsigned char *chunk = data + info.offset;
		const unsigned int	 kind  = RoqU16( chunk );
		const unsigned int	 size  = RoqU16( chunk + 2 ) | RoqU16( chunk + 4 ) << 16;
		if ( size > unsigned( bytes.Num( ) - info.offset - 8 ) || size > 65536 ) {
			break;
		}
		if ( kind == 0x1001 && size == 8 && info.width == 0 ) {
			info.width	= RoqU16( chunk + 8 );
			info.height = RoqU16( chunk + 10 );
			if ( info.width == 0 || info.height == 0 || info.width > 2048 || info.height > 2048 ||
				 info.width % 16 != 0 || info.height % 16 != 0 || RoqU16( chunk + 12 ) != 8 ||
				 RoqU16( chunk + 14 ) != 4 || uint64_t( info.width / 16 ) * ( info.height / 16 ) * 20 + 64 > 32768 ) {
				break;
			}
		} else if ( kind == 0x1011 && info.width != 0 && size >= 2 ) {
			++info.frames;
		} else if ( ( kind == 0x1020 || kind == 0x1021 ) && size > 0 && ( kind == 0x1020 || size % 2 == 0 ) ) {
			++info.audioChunks;
		} else if ( kind != 0x1002 || info.width == 0 || size == 0 || size > 2560 ) {
			break;
		}
		info.offset += 8 + int( size );
	}
	return info.offset == bytes.Num( ) && info.frames > 0;
}

static materialCoverage_t PlannedCoverage( const materialPlan_t &plan ) {
	// Native parsing sees forceOpaque after the individual alphaTest stages.
	if ( plan.ForceOpaque( ) ) {
		return MC_OPAQUE;
	}
	for ( int i = 0; i < plan.stages.Num( ); ++i ) {
		if ( plan.stages[ i ].alphaTest != MATERIAL_ALPHA_NONE ) {
			return MC_PERFORATED;
		}
	}
	return plan.translucent ? MC_TRANSLUCENT : MC_OPAQUE;
}
