static bool ReadGhoulAsset( assetSet_t &assets, const char *path, idList<byte> &bytes, uint64_t &work ) {
	assetReference_t source;
	if ( !assets.Find( path, source ) || !assets.Read( source, bytes, 64u * 1024u * 1024u ) ||
		 assets.Diagnostic( ).references + uint64_t( bytes.Num( ) ) > work ) {
		common->Warning( "jkxQ3Convert: could not read misc_model_ghoul dependency '%s'", path );
		return false;
	}
	work -= assets.Diagnostic( ).references + uint64_t( bytes.Num( ) );
	return true;
}

static bool ExportGhoulModel( assetSet_t &assets, const char *path, const idStr &stem, const float *scale,
							  uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	idList<byte> meshBytes;
	idList<byte> skeletonBytes;
	if ( !ReadGhoulAsset( assets, path, meshBytes, work ) ) {
		return false;
	}
	const char *animation = glmView_t::SourceAnimation( meshBytes.Ptr( ), meshBytes.Num( ) );
	if ( !animation ) {
		return false;
	}
	glaView_t skeleton;
	if ( !strcmp( animation, "*default" ) ) {
		// The shipped comlink and crystal refer to Raven's built-in
		// identity skeleton. There is no matching GLA archive member.
		if ( !skeleton.OpenDefault( ) ) {
			return false;
		}
	} else {
		char member[ 512 ];
		if ( !archiveView_t::Normalize( idStr( animation ) + ".gla", member ) ||
			 !ReadGhoulAsset( assets, member, skeletonBytes, work ) ||
			 !skeleton.Open( skeletonBytes.Ptr( ), skeletonBytes.Num( ) ) ) {
			return false;
		}
	}
	glmView_t mesh;
	if ( !mesh.Open( meshBytes.Ptr( ), meshBytes.Num( ), skeleton ) ) {
		return false;
	}
	const int				 first = owned.Num( );
	const uint64_t			 held  = uint64_t( meshBytes.NumAllocated( ) ) + skeletonBytes.NumAllocated( );
	idList<idStr>			 native;
	idList<const char *>	 materials;
	idList<ravenSkinEntry_t> skin;
	if ( !BindSkeletalMaterials( assets, mesh, "-", stem, held, native, materials, owned, false, NULL, NULL, false,
								 skin ) ) {
		return false;
	}
	for ( int i = first; i < owned.Num( ); ++i ) {
		const int length = fileSystem->ReadFile( owned[ i ], NULL );
		if ( length <= 0 || uint64_t( length ) > work || uint64_t( length ) > output ) {
			return false;
		}
		work -= uint64_t( length );
		output -= uint64_t( length );
	}
	// The active SP_misc_model_ghoul path initializes the model only.
	// Its old Kyle animation experiment is outside the live branch.
	idFile_Memory payload;
	const idStr	  model = outputNamespace.Assets( "models" ) + stem + ".md5mesh";
	bspSettings_t limits;
	limits.maximumReferences = Min( limits.maximumReferences, work );
	if ( !WriteMd5Mesh( payload, mesh, skeleton, limits, materials.Ptr( ), false, scale ) ||
		 uint64_t( payload.Length( ) ) > work ||
		 !PublishSceneMedia( model, payload.GetDataPtr( ), payload.Length( ), output, owned ) ) {
		return false;
	}
	work -= uint64_t( payload.Length( ) );
	const idStr name = idStr( outputNamespace.assets ) + "_" + stem;
	const idStr def	 = "model " + name + "\n{\nmesh " + model + "\n}\n";
	return PublishSceneMedia( "def/" + name + ".def", def.c_str( ), def.Length( ), output, owned );
}

static bool ExportGhoulMedia( const entityView_t &entities, assetSet_t &assets, const char *stem, uint64_t &work,
							  uint64_t &output, idList<idStr> &owned ) {
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( !type || !entities.Equal( *type, "misc_model_ghoul" ) ) {
			continue;
		}
		char		path[ 512 ];
		float		scale[ 3 ];
		const idStr name = idStr( stem ) + va( "_ghoul_%d", i );
		if ( !entities.CopyAssetPath( i, "model", path, sizeof( path ) ) || !idStr::CheckExtension( path, ".glm" ) ||
			 !GhoulScale( entities, i, scale ) ||
			 !ExportGhoulModel( assets, path, name, scale, work, output, owned ) ) {
			common->Warning( "jkxQ3Convert: failed misc_model_ghoul entity %d in '%s'", i, stem );
			return false;
		}
	}
	return true;
}
