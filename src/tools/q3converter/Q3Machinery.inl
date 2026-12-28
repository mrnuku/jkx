// Copyright (C) 2026 JKX
static bool ExportMachineryRig( const char *base, const idStr &stem, bool ion, float scale, idStr &def, uint64_t &work,
								uint64_t &output, idList<idStr> &owned ) {
	const char *mesh	 = ion ? "models/map_objects/imp_mine/ion_cannon.glm" : "models/map_objects/cairn/welder.glm";
	const char *skeleton = ion ? "models/map_objects/imp_mine/ion_cannon.gla" : "*default";
	const idStr name	 = idStr( outputNamespace.assets ) + "_" + stem;
	const idStr path	 = outputNamespace.Assets( "models" ) + stem;
	const int	first	 = owned.Num( );
	skeletalAttachment_t tag = { };
	tag.tagName				 = ion ? "*flash02" : "*flash";
	ExportSkeletal( base, mesh, skeleton, stem, NULL, NULL, "-", 0.0f, false, &owned, &tag, NULL, NULL, 1, false, NULL,
					false, false, false, false, false, false, scale );
	if ( first == owned.Num( ) ) {
		common->Warning( "jkxQ3Convert: machinery needs '%s', '%s' and attachment '%s'", mesh, skeleton, tag.tagName );
		return false;
	}
	def = "model " + name + "_model\n{\nmesh " + path + ".md5mesh\n";
	if ( ion ) {
		// ion_cannon_think freezes model_root after the eight-frame recoil.
		// Ghoul2 runs this range at 0.6 of its normal 20 Hz.
		const int		  clips[][ 3 ] = { { 0, 1, 20 }, { 0, 8, 12 } };
		const char *const poses[]	   = { "idle", "fire" };
		for ( int i = 0; i < 2; ++i ) {
			const idStr animation = stem + "_" + poses[ i ];
			const int	before	  = owned.Num( );
			ExportSkeletal( base, mesh, skeleton, animation, clips[ i ], NULL, NULL, 0.0f, false, &owned, NULL, NULL,
							NULL, 1, false, NULL, false, false, false, false, false, false, scale );
			if ( before == owned.Num( ) ) {
				common->Warning( "jkxQ3Convert: missing ion cannon animation '%s'", poses[ i ] );
				return false;
			}
			def += idStr( "anim " ) + poses[ i ] + " " + path + "_" + poses[ i ] + ".md5anim\n";
		}
	}
	for ( int i = first; i < owned.Num( ); ++i ) {
		const int length = fileSystem->ReadFile( owned[ i ], NULL );
		if ( length <= 0 || uint64_t( length ) > work || uint64_t( length ) > output ) {
			return false;
		}
		work -= uint64_t( length );
		output -= uint64_t( length );
	}
	def += "}\nentityDef " + name + "_binding\n{\n\"model\" \"" + name + "_model\"\n";
	if ( ion ) {
		TurretAttachment( def, tag, 0, false );
		def += "\"turret_damaged_model\" \"" + path + "_damage.lwo\"\n";
	} else {
		// welder_think aims from the bolt back towards the moving pivot.
		def += idStr( "\"flash_bone\" \"" ) + tag.joint + "\"\n";
		def += idStr( "\"flash_offset\" \"" ) + tag.offset.ToString( 9 ) + "\"\n";
	}
	return true;
}

static bool ExportMachinery( const entityView_t &entities, const char *base, const char *scene, assetSet_t &assets,
							 uint64_t held, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	bool cannon = false;
	bool welder = false;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( type ) {
			cannon |= entities.Equal( *type, "misc_ion_cannon" );
			welder |= entities.Equal( *type, "misc_model_welder" );
		}
	}
	if ( cannon ) {
		const idStr		  stem	= idStr( scene ) + "_ion_cannon";
		const idStr		  root	= idStr( outputNamespace.assets ) + "/" + stem;
		const float		  scale = outputNamespace.academy ? 2.0f : 1.0f;
		mapScriptRunner_t pose	= { };
		for ( int axis = 0; axis < 3; ++axis ) {
			pose.placedScale[ axis ] = scale;
		}
		const placedMd3Export_t placed = { pose, assets, held + PathMemory( owned ), work, output };
		idStr					def;
		if ( !ExportStaticMd3( base, "models/map_objects/imp_mine/ion_cannon_damage.md3", stem + "_damage", &owned,
							   NULL, &placed ) ||
			 !ExportMachineryRig( base, stem, true, scale, def, work, output, owned ) ||
			 !ExportIonEffect( assets, root, def, work, output, owned ) ||
			 !ExportIonShield( assets, root, def, work, output, owned ) ) {
			return false;
		}
		def += "}\n";
		const idStr path = idStr( "def/" ) + outputNamespace.assets + "_" + stem + ".def";
		if ( !PublishSceneMedia( path, def.c_str( ), def.Length( ), output, owned ) ) {
			return false;
		}
	}
	if ( welder ) {
		const idStr stem = idStr( scene ) + "_welder";
		const idStr root = idStr( outputNamespace.assets ) + "/" + stem;
		const idStr name = idStr( outputNamespace.assets ) + "_" + stem;
		idStr		def;
		idStr		sounds;
		if ( !ExportMachineryRig( base, stem, false, 1.0f, def, work, output, owned ) ||
			 !TurretSound( assets, root + "_weld", "sound/movers/objects/welding.wav", false, sounds, work, output,
						   owned ) ||
			 !ExportWeldEffect( assets, root, def, work, output, owned ) ) {
			return false;
		}
		def += "\"snd_weld\" \"sound/" + root + "_weld\"\n}\n";
		return PublishSceneMedia( "sound/" + name + ".sndshd", sounds.c_str( ), sounds.Length( ), output, owned ) &&
			   PublishSceneMedia( "def/" + name + ".def", def.c_str( ), def.Length( ), output, owned );
	}
	return true;
}
