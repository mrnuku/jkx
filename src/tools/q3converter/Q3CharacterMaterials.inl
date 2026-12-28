// Copyright (C) 2026 JKX
// Academy's customSkin references three ordinary Raven skins relative to
// the actor directory. Preserve the retail head, torso, lower ordering.
static bool ReadSkeletalSkin( assetSet_t &assets, const char *member, idList<ravenSkinEntry_t> &skin ) {
	idStr	   remaining = member;
	const bool multipart = remaining.Find( '|' ) >= 0;
	if ( multipart && !outputNamespace.academy ) {
		return false;
	}
	idList<unsigned char> bytes;
	for ( int i = 0; i < ( multipart ? 3 : 1 ); ++i ) {
		const int split = remaining.Find( '|' );
		if ( ( split >= 0 ) != ( multipart && i < 2 ) ) {
			return false;
		}
		const idStr			  path = split < 0 ? remaining : remaining.Left( split );
		assetReference_t	  reference;
		idList<unsigned char> part;
		if ( bytes.Num( ) >= 1024 * 1024 || !idStr::CheckExtension( path, ".skin" ) ||
			 !assets.Find( path, reference ) || !assets.Read( reference, part, 1024 * 1024 - bytes.Num( ) ) ||
			 part.Num( ) == 0 ) {
			return false;
		}
		if ( split >= 0 ) {
			remaining = remaining.Mid( split + 1, remaining.Length( ) - split - 1 );
		}
		const int offset = bytes.Num( );
		bytes.SetNum( offset + part.Num( ) );
		memcpy( bytes.Ptr( ) + offset, part.Ptr( ), part.Num( ) );
		if ( split >= 0 ) {
			bytes.Append( '\n' );
		}
	}
	return ReadRavenSkin( bytes.Ptr( ), bytes.Num( ), skin );
}

// Academy composes three Raven skin files before applying the surface switches.
// Native skins remap distinct slots on one mesh per family, even if two slots
// happen to use the same material for the initial appearance.
struct characterPart_t {
	idStr					 name;
	idList<ravenSkinEntry_t> entries;
};

static bool BindCharacterMaterials( assetSet_t &assets, const glmView_t &mesh, const char *stem, uint64_t held,
									idList<idStr> &native, idList<const char *> &materials, idStrList &owned ) {
	const idStr				 dir = idStr( "models/players/" ) + stem;
	idList<assetReference_t> files;
	idList<characterPart_t>	 parts[ 4 ];
	if ( !assets.List( dir, ".skin", files ) ) {
		return false;
	}
	for ( int i = 0; i < files.Num( ); ++i ) {
		idStr name = files[ i ].name;
		name.StripPath( );
		name.StripFileExtension( );
		name.ToLower( );
		const int group = name.Find( "head_" ) == 0	   ? 0
						  : name.Find( "torso_" ) == 0 ? 1
						  : name.Find( "lower_" ) == 0 ? 2
						  : name == "model_default"	   ? 3
													   : -1;
		if ( group < 0 ) {
			continue;
		}
		characterPart_t &part = parts[ group ].Alloc( );
		part.name			  = name;
		if ( !idGameDirPolicy::IsPortableSegment( name ) ||
			 !ReadSkeletalSkin( assets, files[ i ].name, part.entries ) ) {
			common->Warning( "jkxQ3Convert: invalid character part %s", files[ i ].name );
			return false;
		}
	}
	shaderLibrary_t library;
	if ( !library.Open( assets ) || parts[ 3 ].Num( ) != 1 || parts[ 0 ].Num( ) > 64 || parts[ 1 ].Num( ) > 64 ||
		 parts[ 2 ].Num( ) > 64 ) {
		return false;
	}
	const int count = parts[ 0 ].Num( ) * parts[ 1 ].Num( ) * parts[ 2 ].Num( );
	if ( count <= 0 || count > 4096 ) {
		return false;
	}
	idDict		converted;
	idStr		skins;
	const idStr prefix = idStr( "jk3/" ) + stem + "/";
	native.SetNum( mesh.SurfaceCount( ) );
	materials.SetNum( mesh.SurfaceCount( ) );
	for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
		materials[ i ] = NULL;
	}
	uint64_t					work	  = bspSettings_t( ).maximumReferences;
	uint64_t					output	  = 512u * 1024u * 1024u;
	uint64_t					imageWork = output;
	const shaderView_t			implicit;
	const idList<unsigned char> empty;
	for ( int variant = 0; variant <= count; ++variant ) {
		idList<ravenSkinEntry_t> entries;
		idStr					 name = "model_default_model_default_model_default";
		if ( variant == count ) {
			entries = parts[ 3 ][ 0 ].entries;
		} else {
			name.Clear( );
			int index = variant;
			for ( int group = 0; group < 3; ++group ) {
				const characterPart_t &part = parts[ group ][ index % parts[ group ].Num( ) ];
				index /= parts[ group ].Num( );
				if ( group ) {
					name += "_";
				}
				name += part.name;
				for ( int j = 0; j < part.entries.Num( ); ++j ) {
					entries.Append( part.entries[ j ] );
				}
			}
		}
		skins += "skin " + prefix + name + "\n{\n";
		for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
			glmSurface_t surface;
			if ( !mesh.ReadSurface( i, surface ) ) {
				return false;
			}
			const char *shader = RavenSurfaceShader( surface, entries );
			if ( !shader ) {
				continue;
			}
			char normalized[ 512 ];
			if ( !archiveView_t::Normalize( shader, normalized ) ) {
				return false;
			}
			if ( !converted.FindKey( normalized ) ) {
				const libraryDefinition_t *def	= library.Definition( library.FindModelShader( normalized ) );
				const libraryFile_t		  *file = def ? library.File( def->file ) : NULL;
				const idStr				   key	= va( "%s_part_%d", stem, converted.GetNumKeyVals( ) );
				idStr					   material;
				if ( !ExportMaterial( assets, file ? file->view : implicit, file ? file->bytes : empty,
									  def ? def->shader : -1, held + library.MemoryBytes( ), key, material, owned, work,
									  output, imageWork, file ? NULL : normalized, NULL, true, NULL, false, false,
									  false, false, false, false, true ) ) {
					common->Warning( "jkxQ3Convert: %s %s surface %s material %s", stem, name.c_str( ), surface.name,
									 normalized );
					return false;
				}
				converted.Set( normalized, material );
			}
			if ( !materials[ i ] ) {
				native[ i ]	   = prefix + va( "surface_%d", i );
				materials[ i ] = native[ i ].c_str( );
			}
			skins += native[ i ] + " " + converted.GetString( normalized ) + "\n";
		}
		skins += "* " + prefix + "hidden\n}\n";
	}
	const idStr path	 = idStr( "skins/jk3/" ) + stem + ".skin";
	if ( !PublishGeneratedFile( path, skins, skins.Length( ) ) ) {
		return false;
	}
	owned.Append( path );
	common->Printf( "jkxQ3Convert: %s %d appearances plus default, %d materials\n", stem, count,
					converted.GetNumKeyVals( ) );
	return true;
}

// NPC_ParseParms accepts multiple surface names in one quoted surfOn
// or surfOff value. Jedi2 switches both the head and its face.
static bool ActorSurfaceListed( const char *list, const char *name ) {
	while ( list && *list ) {
		list += strspn( list, " \t\r\n" );
		const size_t length = strcspn( list, " \t\r\n" );
		if ( length == strlen( name ) && !idStr::Icmpn( list, name, int( length ) ) ) {
			return true;
		}
		list += length;
	}
	return false;
}

static const char *ActorSurfaceShader( glmSurface_t &surface, const idList<ravenSkinEntry_t> &skin, bool walker,
									   const char *enabledSurface ) {
	// Outcast SP_misc_atst_drivable explicitly enables the underside when
	// the hatch opens. Keep its authored name and let the seat suppress it
	// while occupied. Skin directives and all other hidden geometry still apply.
	if ( ( walker && !idStr::Icmp( surface.name, "head_hatchcover_off" ) ) ||
		 ActorSurfaceListed( enabledSurface, surface.name ) ) {
		surface.flags &= ~2u;
	}
	return RavenSurfaceShader( surface, skin );
}
