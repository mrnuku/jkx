// Copyright (C) 2026 JKX
static bool ReadGhoulAsset( assetSet_t &assets, const char *path, idList<byte> &bytes, uint64_t &work ) {
	assetReference_t source;
	if ( !assets.Find( path, source ) || !assets.Read( source, bytes, 64u * 1024u * 1024u ) ||
		 assets.Diagnostic( ).references + uint64_t( bytes.Num( ) ) > work ) {
		common->Warning( "jkxQ3Convert: could not read GLM dependency '%s'", path );
		return false;
	}
	work -= assets.Diagnostic( ).references + uint64_t( bytes.Num( ) );
	return true;
}

struct trainMotion_t {
	int	 first;
	int	 end;
	bool loop;
};

static bool ExportTrainClip( const glmView_t &mesh, const glaView_t &skeleton, const idStr &path, int first, int count,
							 bool loop, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	idFile_Memory clip;
	bspSettings_t limits;
	limits.maximumReferences = Min( limits.maximumReferences, work );
	if ( !WriteMd5Anim( clip, mesh, skeleton, first, count, 20, limits, 0.0f, false, 0, loop ) ||
		 uint64_t( clip.Length( ) ) > work ||
		 !PublishSceneMedia( path, clip.GetDataPtr( ), clip.Length( ), output, owned ) ) {
		return false;
	}
	work -= uint64_t( clip.Length( ) );
	return true;
}

static bool ExportGhoulModel( assetSet_t &assets, const char *path, const idStr &stem, const float *scale,
							  uint64_t &work, uint64_t &output, idList<idStr> &owned,
							  const trainMotion_t *motion = NULL ) {
	// Only placed Ghoul models supply a transform. Inventory models are
	// unscaled and rigid, so they can be placed independently by every rack.
	const bool	pickup = !scale;
	const idStr model =
		pickup ? StaticModelPath( path, idVec3( 1, 1, 1 ) ) : outputNamespace.Assets( "models" ) + stem + ".md5mesh";
	const bool	 existing = pickup && fileSystem->ReadFile( model, NULL ) >= 0;
	idList<byte> meshBytes;
	idList<byte> skeletonBytes;
	if ( !ReadGhoulAsset( assets, path, meshBytes, work ) ) {
		return false;
	}
	const char *animation = glmView_t::SourceAnimation( meshBytes.Ptr( ), meshBytes.Num( ) );
	if ( !animation || ( pickup && strcmp( animation, "*default" ) ) ) {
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
	if ( !BindSkeletalMaterials( assets, mesh, "-", stem, held, native, materials, owned, false, NULL, NULL, existing,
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
	if ( pickup ) {
		if ( !WriteRigidGlm( payload, mesh, materials.Ptr( ) ) || uint64_t( payload.Length( ) ) > work ) {
			return false;
		}
		work -= uint64_t( payload.Length( ) );
		if ( existing ) {
			// A loose map can follow the player equipment export. Verify the
			// prior mesh without adding it to this transaction's rollback.
			void	  *bytes = NULL;
			const int  size	 = fileSystem->ReadFile( model, &bytes );
			const bool equal = bytes && size == payload.Length( ) && !memcmp( bytes, payload.GetDataPtr( ), size );
			if ( bytes ) {
				fileSystem->FreeFile( bytes );
			}
			return equal;
		}
		return PublishSceneMedia( model, payload.GetDataPtr( ), payload.Length( ), output, owned );
	}
	bspSettings_t limits;
	limits.maximumReferences = Min( limits.maximumReferences, work );
	if ( !WriteMd5Mesh( payload, mesh, skeleton, limits, materials.Ptr( ), false, scale ) ||
		 uint64_t( payload.Length( ) ) > work ||
		 !PublishSceneMedia( model, payload.GetDataPtr( ), payload.Length( ), output, owned ) ) {
		return false;
	}
	work -= uint64_t( payload.Length( ) );
	const idStr name = idStr( outputNamespace.assets ) + "_" + stem;
	idStr		def	 = "model " + name + "\n{\nmesh " + model + "\n";
	if ( motion ) {
		glaBone_t	root;
		const idStr prefix = outputNamespace.Assets( "models" ) + stem;
		const idStr clip   = prefix + ".md5anim";
		// InitMover drives model_root, independently of the train's collision
		// and trajectory. ICARUS frame numbers index the entire authored GLA.
		if ( !skeleton.ReadBone( 0, root ) || root.parent != -1 || idStr::Icmp( root.name, "model_root" ) ||
			 !ExportTrainClip( mesh, skeleton, clip, 0, skeleton.FrameCount( ), false, work, output, owned ) ) {
			return false;
		}
		def += "anim train_root " + clip + "\n";
		if ( motion->loop ) {
			const idStr cycle = prefix + "_loop.md5anim";
			if ( motion->first < 0 || motion->end <= motion->first || motion->end > skeleton.FrameCount( ) ||
				 !ExportTrainClip( mesh, skeleton, cycle, motion->first, motion->end - motion->first, true, work,
								   output, owned ) ) {
				return false;
			}
			def += "anim train_loop " + cycle + "\n";
		}
		def += "}\nentityDef " + name +
			   "_attachment\n{\n\"spawnclass\" \"idAnimatedEntity\"\n"
			   "\"noclipmodel\" \"1\"\n\"noshadows\" \"1\"\n\"train_model\" \"1\"\n\"model\" \"" +
			   name + "\"\n";
	}
	def += "}\n";
	return PublishSceneMedia( "def/" + name + ".def", def.c_str( ), def.Length( ), output, owned );
}

static bool BindWeaponPickup( const char *base, assetSet_t &assets, const char *member, uint64_t &work,
							  uint64_t &output, idList<idStr> &owned ) {
	if ( !WeaponPickup( member ) ) {
		return false;
	}
	conversionContext_t &context = ConversionContext( );
	conversionContext_t *parent	 = context.recipe;
	if ( parent && parent != &context && !context.mods.Num( ) && context.output.academy == parent->recipeAcademy &&
		 !parent->sourceRoot.Cmp( base ) && ( !outputNamespace.modelRemaps || !outputNamespace.modelRemaps->Num( ) ) ) {
		for ( int i = 0; i < parent->items.Num( ); ++i ) {
			if ( !parent->items[ i ].member.Cmp( member ) ) {
				++parent->itemUses;
				return fileSystem->ReadFile( StaticModelPath( member, idVec3( 1, 1, 1 ) ), NULL ) > 0;
			}
		}
	}
	idStr stem;
	idStr( member ).ExtractFileBase( stem );
	return ExportGhoulModel( assets, member, stem, NULL, work, output, owned );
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
