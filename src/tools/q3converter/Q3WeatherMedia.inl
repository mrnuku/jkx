// Outcast CRainSystem derives alpha from the red channel, retaining the
// original RGB. A makeAlpha stage would lose the color gradient.
static bool ExportRainOutcast( assetSet_t &assets, const idStr &name, idStr &materials, uint64_t &work,
							   uint64_t &output, idList<idStr> &owned ) {
	assetReference_t source;
	idList<byte>	 bytes;
	if ( !assets.Find( "gfx/world/rain.jpg", source ) || !assets.Read( source, bytes, 1024u * 1024u ) ||
		 assets.Diagnostic( ).references > work ) {
		return false;
	}
	work -= assets.Diagnostic( ).references;
	imageDecodeSettings_t limits;
	limits.memoryLimit		= 1024u * 1024u;
	limits.maximumDimension = 256;
	limits.maximumPixels	= 256u * 256u;
	limits.maximumWork		= work;
	imageDecodeDiagnostic_t diagnostic;
	idList<byte>			pixels;
	int						width;
	int						height;
	if ( !R_DecodeJpegMemory( bytes.Ptr( ), bytes.Num( ), pixels, width, height, limits, diagnostic ) ||
		 diagnostic.work + uint64_t( width ) * height > work || pixels.Num( ) != width * height * 4 ) {
		return false;
	}
	work -= diagnostic.work + uint64_t( width ) * height;
	bytes.SetNum( pixels.Num( ) + 18 );
	memset( bytes.Ptr( ), 0, 18 );
	bytes[ 2 ]	= 2;
	bytes[ 12 ] = byte( width );
	bytes[ 13 ] = byte( width >> 8 );
	bytes[ 14 ] = byte( height );
	bytes[ 15 ] = byte( height >> 8 );
	bytes[ 16 ] = 32;
	bytes[ 17 ] = 40;
	for ( int i = 0; i < pixels.Num( ); i += 4 ) {
		bytes[ i + 18 ] = pixels[ i + 2 ];
		bytes[ i + 19 ] = pixels[ i + 1 ];
		bytes[ i + 20 ] = pixels[ i ];
		bytes[ i + 21 ] = pixels[ i ];
	}
	const idStr texture = "textures/" + name + ".tga";
	if ( !PublishSceneMedia( texture, bytes.Ptr( ), bytes.Num( ), output, owned ) ) {
		return false;
	}
	materials += name + "\n{\nnoShadows\ntranslucent\ntwoSided\n{\nblend blend\nnearest\nclamp\nmap " + texture +
				 "\nvertexColor\n}\n}\n";
	return true;
}

static bool ExportWeatherMedia( const bspView_t &bsp, const char *stem, bool multiplayer, assetSet_t &assets,
								idStr names[ 4 ], uint64_t held, uint64_t &work, uint64_t &output,
								idList<idStr> &owned ) {
	const bool academy = outputNamespace.academy;
	if ( multiplayer && !academy ) {
		return true;
	}
	entitySettings_t limits;
	limits.limits.maximumReferences = work;
	const uint64_t used				= held + assets.MemoryBytes( ) + PathMemory( owned );
	if ( used >= limits.limits.memoryLimit ) {
		return false;
	}
	limits.limits.memoryLimit -= size_t( used );
	entityView_t entities;
	if ( !entities.Open( bsp, limits ) ) {
		return false;
	}
	work -= entities.Diagnostic( ).references;
	bool needed[ 4 ] = { };
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( !type ) {
			continue;
		}
		const bool rain = entities.Equal( *type, "fx_rain" );
		const bool snow = entities.Equal( *type, "fx_snow" );
		const bool wind = academy && entities.Equal( *type, "fx_wind" );
		if ( !rain && !snow && !wind ) {
			if ( multiplayer && entities.Equal( *type, "fx_spacedust" ) ) {
				needed[ 2 ] = true;
			}
			continue;
		}
		float raw = 0;
		bool  found;
		if ( !entities.Scalar( i, "spawnflags", raw, found ) || raw < 0 || raw >= 2147483648.0f ) {
			return false;
		}
		const int flags = int( raw );
		// Academy campaign maps without intensity flags use OpenJK's drizzle.
		// Wind can also carry fog independently of rain or snow.
		if ( rain ) {
			needed[ 0 ] |= !multiplayer || !flags || ( flags & 15 );
			needed[ 3 ] |= academy && ( ( flags & 32 ) || ( flags & 7 ) == 4 );
		} else if ( snow ) {
			needed[ 1 ] |= !academy || multiplayer || !( flags & 7 ) || ( flags & 3 ) == 2;
			needed[ 3 ] |= academy && ( multiplayer || !( flags & 7 ) || ( flags & 8 ) );
		} else {
			needed[ 3 ] |= ( flags & 96 ) != 0;
		}
	}
	const idStr		  root	   = idStr( outputNamespace.assets ) + "/" + stem + "_weather";
	const char *const suffix[] = { "_rain", "_snow", "_dust", "_fog" };
	const char *const images[] = { "gfx/world/rain.jpg", "gfx/effects/snowflake1.tga", "gfx/effects/snowpuff1.tga",
								   "gfx/effects/alpha_smoke2b.tga" };
	idStr			  materials;
	for ( int i = 0; i < 4; ++i ) {
		if ( !needed[ i ] ) {
			continue;
		}
		if ( entities.MemoryBytes( ) + 3u * 1024u * 1024u > limits.limits.memoryLimit ) {
			return false;
		}
		names[ i ] = root + suffix[ i ];
		if ( academy ) {
			if ( !PanelImage( assets, root, suffix[ i ], images[ i ], "add", "vertexColor", materials, work, output,
							  owned ) ) {
				return false;
			}
		} else if ( i == 0 ) {
			if ( !ExportRainOutcast( assets, names[ i ], materials, work, output, owned ) ) {
				return false;
			}
		} else {
			// Outcast snow falls as untextured GL points.
			materials +=
				names[ i ] + "\n{\nnoShadows\ntranslucent\ntwoSided\n{\nblend blend\nmap _white\nvertexColor\n}\n}\n";
		}
	}
	return materials.IsEmpty( ) ||
		   PublishSceneMedia( "materials/" + root + ".mtr", materials.c_str( ), materials.Length( ), output, owned );
}
