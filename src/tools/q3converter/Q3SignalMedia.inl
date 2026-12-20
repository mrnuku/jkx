// CG_General points env/light_cone along tag_flash's first basis vector.
// The cylinder has its own image and the remaining five layers share one
// flare image. Academy's rocket trooper effect is a different beam.
static bool ExportSpotlightEffect( assetSet_t &assets, const idStr &root, idStr &def, uint64_t &work, uint64_t &output,
								   idList<idStr> &owned ) {
	assetReference_t source;
	idList<byte>	 bytes;
	if ( !assets.Find( "effects/env/light_cone.efx", source ) || !assets.Read( source, bytes, 64u * 1024u ) ||
		 assets.Diagnostic( ).references + uint64_t( bytes.Num( ) ) > work ) {
		common->Warning( "jkxQ3Convert: misc_spotlight requires effects/env/light_cone.efx" );
		return false;
	}
	work -= assets.Diagnostic( ).references + uint64_t( bytes.Num( ) );
	bytes.Append( 0 );
	idLexer lex( LEXFL_ALLOWPATHNAMES | LEXFL_NOFATALERRORS );
	if ( !lex.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, source.name ) ) {
		return false;
	}
	idToken token;
	idStr	shaders[ 2 ];
	int		layers = 0;
	while ( lex.ReadToken( &token ) ) {
		if ( token.Icmp( "shaders" ) ) {
			continue;
		}
		if ( !lex.ExpectTokenString( "[" ) || !lex.ReadToken( &token ) || !lex.ExpectTokenString( "]" ) ) {
			return false;
		}
		if ( layers < 2 ) {
			shaders[ layers ] = token;
		} else if ( token.Icmp( shaders[ 1 ] ) ) {
			return false;
		}
		++layers;
	}
	idStr materials;
	if ( lex.HadError( ) || layers != 6 ||
		 !PanelImage( assets, root, "_cone", shaders[ 0 ] + ".jpg", "add", "vertexColor", materials, work, output,
					  owned ) ||
		 !PanelImage( assets, root, "_flare", shaders[ 1 ] + ".jpg", "add", "vertexColor", materials, work, output,
					  owned ) ||
		 !PublishSceneMedia( "materials/" + root + ".mtr", materials.c_str( ), materials.Length( ), output, owned ) ) {
		return false;
	}
	def += "\"mtr_cone\" \"" + root + "_cone\"\n\"mtr_flare\" \"" + root + "_flare\"\n";
	return true;
}

static bool SpotlightTag( assetSet_t &assets, const char *member, idStr &def, uint64_t held, uint64_t &work ) {
	assetReference_t source;
	idList<byte>	 bytes;
	bspSettings_t	 limits;
	if ( held >= limits.memoryLimit || assets.MemoryBytes( ) >= limits.memoryLimit - held ) {
		return false;
	}
	limits.memoryLimit -= size_t( held + assets.MemoryBytes( ) );
	if ( !assets.Find( member, source ) || !assets.Read( source, bytes, limits.memoryLimit ) ||
		 assets.Diagnostic( ).references + uint64_t( bytes.Num( ) ) > work ) {
		common->Warning( "jkxQ3Convert: misc_spotlight requires %s", member );
		return false;
	}
	work -= assets.Diagnostic( ).references + uint64_t( bytes.Num( ) );
	limits.maximumReferences = work;
	idList<md3TagPose_t> poses;
	if ( !ReadMd3TagTrack( bytes.Ptr( ), bytes.Num( ), "tag_flash", false, limits, poses ) || poses.Num( ) != 1 ) {
		common->Warning( "jkxQ3Convert: invalid tag_flash in %s", member );
		return false;
	}
	const md3TagPose_t &pose = poses[ 0 ];
	def += va( "\"flash_offset\" \"%.9g %.9g %.9g\"\n", pose.origin[ 0 ], pose.origin[ 1 ], pose.origin[ 2 ] );
	def +=
		va( "\"flash_forward\" \"%.9g %.9g %.9g\"\n", pose.axis[ 0 ][ 0 ], pose.axis[ 0 ][ 1 ], pose.axis[ 0 ][ 2 ] );
	return true;
}

static bool ExportSignalMedia( const entityView_t &entities, const char *base, const char *scene, assetSet_t &assets,
							   uint64_t held, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	bool beacon	   = false;
	bool spotlight = false;
	bool camera	   = false;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( type ) {
			beacon |= outputNamespace.academy && entities.Equal( *type, "misc_model_beacon" );
			camera |= outputNamespace.academy && entities.Equal( *type, "misc_camera" );
			spotlight |= entities.Equal( *type, "misc_spotlight" ) && entities.Find( i, "target" ) != NULL;
		}
	}
	mapScriptRunner_t pose = { };
	for ( int axis = 0; axis < 3; ++axis ) {
		pose.placedScale[ axis ] = 1;
	}
	if ( camera ) {
		const idStr				stem = idStr( scene ) + "_security_camera";
		const idStr				root = idStr( outputNamespace.assets ) + "/" + stem;
		const placedMd3Export_t head = { pose, assets, held + PathMemory( owned ), work, output };
		if ( !ExportStaticMd3( base, "models/map_objects/kejim/impcam.md3", stem + "_head", &owned, NULL, &head ) ) {
			return false;
		}
		const placedMd3Export_t mount = { pose, assets, held + PathMemory( owned ), work, output };
		idStr					sounds;
		if ( !ExportStaticMd3( base, "models/map_objects/kejim/impcam_base.md3", stem + "_base", &owned, NULL,
							   &mount ) ||
			 !TurretSound( assets, root, "sound/movers/objects/cameramove_lp2.wav", true, sounds, work, output,
						   owned ) ||
			 !PublishSceneMedia( idStr( "sound/" ) + outputNamespace.assets + "_" + stem + ".sndshd", sounds.c_str( ),
								 sounds.Length( ), output, owned ) ) {
			return false;
		}
	}
	if ( spotlight ) {
		const char			   *member = "models/map_objects/imp_mine/spotlight.md3";
		const idStr				stem   = idStr( scene ) + "_spotlight";
		const idStr				name   = idStr( outputNamespace.assets ) + "_" + stem;
		const idStr				root   = idStr( outputNamespace.assets ) + "/" + stem;
		const placedMd3Export_t placed = { pose, assets, held + PathMemory( owned ), work, output };
		idStr					def	   = "entityDef " + name + "_binding\n{\n\"model\" \"models/" + root + ".lwo\"\n";
		if ( !SpotlightTag( assets, member, def, placed.held, work ) ||
			 !ExportStaticMd3( base, member, stem, &owned, NULL, &placed ) ||
			 !ExportSpotlightEffect( assets, root, def, work, output, owned ) ) {
			return false;
		}
		def += "}\n";
		if ( !PublishSceneMedia( "def/" + name + ".def", def.c_str( ), def.Length( ), output, owned ) ) {
			return false;
		}
	}
	if ( beacon ) {
		const char			   *member = "models/map_objects/wedge/beacon.md3";
		const idStr				stem   = idStr( scene ) + "_beacon";
		const idStr				name   = idStr( outputNamespace.assets ) + "_" + stem;
		const idStr				root   = idStr( outputNamespace.assets ) + "/" + stem;
		const placedMd3Export_t placed = { pose, assets, held + PathMemory( owned ), work, output };
		// Keep all 61 vertex frames and rebind their materials. Deployment
		// plays through frame 30, then the live signal cycles through 31..60.
		int frames = 0;
		if ( !ExportStaticMd3( base, member, NULL, &owned, NULL, &placed, true, &frames ) || frames < 61 ) {
			common->Warning( "jkxQ3Convert: misc_model_beacon requires frames 0..60 in %s", member );
			return false;
		}
		idStr model = StaticModelPath( member, idVec3( 1, 1, 1 ) );
		model.SetFileExtension( "md3" );
		idStr		sounds;
		const idStr def = "entityDef " + name + "_binding\n{\n\"model\" \"" + model + "\"\n\"snd_signal\" \"sound/" +
						  root + "\"\n}\n";
		return TurretSound( assets, root, "sound/interface/ammocon_run.wav", true, sounds, work, output, owned ) &&
			   PublishSceneMedia( "sound/" + name + ".sndshd", sounds.c_str( ), sounds.Length( ), output, owned ) &&
			   PublishSceneMedia( "def/" + name + ".def", def.c_str( ), def.Length( ), output, owned );
	}
	return true;
}
