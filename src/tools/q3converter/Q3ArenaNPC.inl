// The non-vehicle Siege NPCs have their own skeletons. R5-D2 shares
// R2-D2's animation bank, including its unusually short idle clip.
static bool ExportArenaNPC( const char *base, const char *scene, const char *role, assetSet_t &assets, idStr &decl,
							uint64_t &output, idList<idStr> &owned ) {
	idDict profile;
	if ( !ReadArenaNPCProfile( assets, role, profile ) ) {
		return false;
	}
	const idStr model	 = profile.GetString( "playerModel" );
	const idStr skin	 = profile.GetString( "customSkin", "default" );
	const idStr name	 = idStr( outputNamespace.assets ) + "_" + scene + "_npc_" + role;
	const idStr stem	 = idStr( scene ) + "_npc_" + role;
	const idStr path	 = outputNamespace.Assets( "models" ) + stem;
	const idStr rig		 = model == "r5d2" ? "r2d2" : model.c_str( );
	const idStr mesh	 = "models/players/" + model + "/model.glm";
	const idStr gla		 = "models/players/" + rig + "/" + rig + ".gla";
	const idStr material = "models/players/" + model + "/model_" + skin + ".skin";
	const float scale	 = profile.GetFloat( "scale", "100" ) / 100.0f;
	idStr		kind	 = profile.GetString( "class" );
	kind.StripLeading( "class_" );
	if ( !idGameDirPolicy::IsPortableSegment( model ) || !idGameDirPolicy::IsPortableSegment( skin ) ||
		 !idGameDirPolicy::IsPortableSegment( kind ) || !( scale > 0 && scale <= 10 ) ) {
		return false;
	}
	const int before = owned.Num( );
	ExportSkeletal( base, mesh, gla, stem, NULL, NULL, material, 0.0f, false, &owned, NULL, NULL, NULL, 1, false, NULL,
					false, false, false, false, false, false, scale );
	if ( owned.Num( ) <= before ) {
		return false;
	}
	// The hashed skeleton/clip banks are shared. Only scene-local files
	// are reclaimed with this map.
	owned.Append( path + ".q3anims" );
	owned.Append( va( "def/%s_sight_%s.def", outputNamespace.assets, stem.c_str( ) ) );
	for ( int i = before; i < owned.Num( ); ++i ) {
		const int length = fileSystem->ReadFile( owned[ i ], NULL );
		if ( length <= 0 || uint64_t( length ) > output ) {
			return false;
		}
		output -= uint64_t( length );
	}
	idDict clips;
	if ( !ReadGameplayClipLibrary( path + ".q3anims", clips ) ) {
		return false;
	}
	decl += "model " + name + "_model {\nmesh " + path + ".md5mesh\n";
	const char *const aliases[][ 2 ] = {
		{ "idle", "BOTH_STAND1" }, { "walk", "BOTH_WALK1" }, { "run", "BOTH_RUN1" }, { "death", "BOTH_DEATH1" } };
	for ( const char *const( &alias )[ 2 ] : aliases ) {
		const char *animation = clips.GetString( alias[ 1 ] );
		if ( !*animation ) {
			if ( model == "r5d2" && !idStr::Cmp( alias[ 0 ], "death" ) ) {
				continue;
			}
			return false;
		}
		decl += va( "anim %s %s\n", alias[ 0 ], animation );
	}
	const int width	 = profile.GetInt( "width", "15" );
	const int height = profile.GetInt( "height", "64" );
	if ( width < 1 || height < 1 || width > 1024 || height > 2048 ) {
		return false;
	}
	decl += "}\nentityDef " + name + " {\n\"spawnclass\" \"jkxNPC\"\n\"title\" \"jk3\"\n\"networkSync\" \"1\"\n";
	decl += "\"model\" \"" + name + "_model\"\n\"npc_type\" \"" + role + "\"\n\"npc_class\" \"" + kind + "\"\n";
	decl += va( "\"mins\" \"-%d -%d 0\"\n\"maxs\" \"%d %d %d\"\n", width, width, width, width, height );
	decl += va( "\"eye_height\" \"%d\"\n\"npc_profile_health\" \"%d\"\n\"health\" \"%d\"\n", height - 4,
				profile.GetInt( "health" ), profile.GetInt( "health", "100" ) );
	if ( kind == "rancor" || kind == "wampa" ) {
		decl += va( "\"mass\" \"%d\"\n", kind == "rancor" ? 1000 : 300 );
	}
	NPCProfileFields( profile, decl );
	decl += va( "\"turn_rate\" \"%g\"\n", profile.GetFloat( "yawSpeed", "90" ) );
	decl += "}\nentityDef " + name + "_spawner {\n\"spawnclass\" \"jkxNPCSpawner\"\n\"networkSync\" \"0\"\n";
	decl += "\"noclipmodel\" \"1\"\n\"def_npc\" \"" + name + "\"\n}\n";
	return true;
}

static bool ExportArenaNPCs( const entityView_t &entities, const char *base, const char *scene, assetSet_t &assets,
							 uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	idDict seen;
	idStr  decl;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const char *role = ArenaNPCRole( entities, i );
		if ( !role || seen.FindKey( role ) ) {
			continue;
		}
		if ( !work || !ExportArenaNPC( base, scene, role, assets, decl, output, owned ) ) {
			common->Warning( "jkxQ3Convert: could not export arena NPC %s", role );
			return false;
		}
		--work;
		seen.SetBool( role, true );
	}
	return decl.IsEmpty( ) || PublishSceneMedia( idStr( "def/" ) + outputNamespace.assets + "_" + scene + "_npcs.def",
												 decl.c_str( ), decl.Length( ), output, owned );
}
