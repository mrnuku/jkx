// Outcast supplies the actual Mine Monster rig. Academy retains the AI but
// does not ship this model. Never substitute a humanoid animation library.
static bool BuildMineMonster( const char *base, assetSet_t &assets, idStr &out, idStr &sounds, idList<idStr> &owned ) {
	const char *role = "minemonster";
	idDict		profile;
	if ( !ReadOutcastNPCProfile( assets, role, profile ) || idStr::Icmp( profile.GetString( "playerModel" ), role ) ) {
		return false;
	}
	const char *model = "models/players/minemonster/model.glm";
	const char *rig	  = "models/players/minemonster/minemonster.gla";
	ExportSkeletal( base, model, rig, role, NULL, NULL, "models/players/minemonster/model_default.skin", 0.0f, false,
					&owned );
	if ( !owned.Num( ) ) {
		return false;
	}
	out					  = "model minemonster_model {\nmesh models/jk2/minemonster.md5mesh\n";
	const char *clips[]	  = { "BOTH_STAND1",  "BOTH_RUN1",	  "BOTH_WALK1",	  "BOTH_DEATH1",
							  "BOTH_PAIN1",	  "BOTH_ATTACK1", "BOTH_ATTACK2", "BOTH_ATTACK3",
							  "BOTH_ATTACK4", "BOTH_STAND2",  "BOTH_DEAD1",	  "BOTH_RUN1START" };
	const char *aliases[] = { "idle", "run", "walk", "death", "pain" };
	for ( int i = 0; i < int( sizeof( clips ) / sizeof( clips[ 0 ] ) ); ++i ) {
		idStr stem = va( "%s_%s", role, clips[ i ] );
		stem.ToLower( );
		const int before = owned.Num( );
		ExportSkeletal( base, model, rig, stem, NULL, clips[ i ], NULL, 0.0f, false, &owned );
		if ( owned.Num( ) == before ) {
			common->Warning( "jkxQ3Convert: missing Mine Monster clip %s", clips[ i ] );
			return false;
		}
		// minemonster/animsounds.cfg has one LOWERSOUNDS event at
		// source frame zero. This rig has a single full-body channel.
		const char *event = !idStr::Cmp( clips[ i ], "BOTH_RUN1" ) ? " {\nframe 1 sound_body jk2/mine/scuttle\n}" : "";
		out += va( "anim %s models/jk2/%s.md5anim%s\n", clips[ i ], stem.c_str( ), event );
		if ( i < int( sizeof( aliases ) / sizeof( aliases[ 0 ] ) ) ) {
			out += va( "anim %s models/jk2/%s.md5anim%s\n", aliases[ i ], stem.c_str( ), event );
		}
	}
	out += "}\nentityDef damage_mine_bite {\n\"damage\" \"1\"\n\"knockback\" \"0\"\n\"noDifficultyScale\" "
		   "\"1\"\n\"noDynamicProtection\" \"1\"\n}\n"
		   "entityDef minemonster {\n\"spawnclass\" \"jkxMineMonster\"\n\"title\" \"jk2\"\n\"model\" "
		   "\"minemonster_model\"\n"
		   "\"npc_type\" \"minemonster\"\n\"npc_class\" \"minemonster\"\n\"team\" \"1\"\n\"use_combat_bbox\" "
		   "\"1\"\n\"use_aas\" \"aas32\"\n\"offsetModel\" \"0 0 24\"\n";
	const int width	 = profile.GetInt( "width", "9" );
	const int height = profile.GetInt( "height", "30" );
	out += va( "\"mins\" \"-%d -%d 0\"\n\"maxs\" \"%d %d %d\"\n\"eye_height\" \"%d\"\n", width, width, width, width,
			   height, height - 6 );
	out += va( "\"health\" \"%d\"\n\"turn_rate\" \"%d\"\n", profile.GetInt( "health", "40" ),
			   profile.GetInt( "yawSpeed", "160" ) );
	NPCProfileFields( profile, out, false );
	uint64_t	output	 = 16u * 1024u * 1024u;
	uint64_t	work	 = bspSettings_t( ).maximumReferences;
	const char *groups[] = { "bite", "miss", "pain", "death", "scuttle" };
	for ( const char *group : groups ) {
		const bool death   = !idStr::Cmp( group, "death" );
		const bool scuttle = !idStr::Cmp( group, "scuttle" );
		const int  count   = death ? 3 : scuttle ? 5 : 4;
		for ( int i = 1; i <= count; ++i ) {
			const idStr		 cue	= va( "%s%d", group, !idStr::Cmp( group, "pain" ) ? 25 * i : i );
			const idStr		 key	= "jk2/mine/" + cue;
			const idStr		 member = "sound/chars/mine/misc/" + cue + ".mp3";
			const idStr		 sample = "sound/" + key + ".wav";
			assetReference_t source;
			if ( !ResolveIcarusSound( assets, member, source ) ||
				 !ExportResolvedSound( assets, source, sample, 1024u * 1024u, &output, &work ) ) {
				common->Warning( "jkxQ3Convert: missing Mine Monster cue %s", member.c_str( ) );
				return false;
			}
			owned.Append( sample );
			sounds += key + "\n{\nminDistance 2\nmaxDistance 30.48\n" + sample + "\n}\n";
			out += va( "\"snd_%s\" \"%s\"\n", cue.c_str( ), key.c_str( ) );
		}
	}
	sounds += "jk2/mine/scuttle\n{\nminDistance 2\nmaxDistance 30.48\n";
	for ( int i = 1; i <= 5; ++i ) {
		sounds += va( "sound/jk2/mine/scuttle%d.wav\n", i );
	}
	sounds += "}\n";
	out += "\"snd_death\" \"jk2/mine/death1\"\n}\n";
	return true;
}

static bool BuildGlider( const char *base, assetSet_t &assets, idStr &out, idList<idStr> &owned ) {
	idDict profile;
	if ( !ReadOutcastNPCProfile( assets, "glider", profile ) ||
		 idStr::Icmp( profile.GetString( "playerModel" ), "glider" ) ) {
		return false;
	}
	const char *mesh  = "models/players/glider/model.glm";
	const char *rig	  = "models/players/glider/model.gla";
	int			start = owned.Num( );
	ExportSkeletal( base, mesh, rig, "glider", NULL, NULL, "models/players/glider/model_default.skin", 0.0f, true,
					&owned );
	if ( owned.Num( ) == start ) {
		return false;
	}
	start = owned.Num( );
	ExportSkeletal( base, mesh, rig, "glider_fly", NULL, "GLIDER_FLY", NULL, 0.0f, false, &owned );
	if ( owned.Num( ) == start ) {
		return false;
	}
	// Glider has just GLIDER_FLY and empty sound tables. Keep its neutral
	// NPC definition independent of the hostile Mine Monster.
	out += "model glider_model {\nmesh models/jk2/glider.md5mesh\n"
		   "anim GLIDER_FLY models/jk2/glider_fly.md5anim\nanim idle models/jk2/glider_fly.md5anim\n}\n"
		   "entityDef glider {\n\"spawnclass\" \"jkxNPC\"\n\"title\" \"jk2\"\n\"model\" \"glider_model\"\n"
		   "\"npc_type\" \"glider\"\n\"npc_class\" \"glider\"\n\"team\" \"2\"\n\"use_combat_bbox\" \"1\"\n"
		   "\"mins\" \"-16 -16 0\"\n\"maxs\" \"16 16 64\"\n\"offsetModel\" \"0 0 24\"\n\"eye_height\" \"58\"\n";
	out += va( "\"health\" \"%d\"\n\"turn_rate\" \"%d\"\n", profile.GetInt( "health", "100" ),
			   profile.GetInt( "yawSpeed", "90" ) );
	NPCProfileFields( profile, out, false );
	out += "}\n";
	return true;
}

static void ExportJK2MineMedia( const char *base ) {
	const idStr def		= "def/minemonster.def";
	const idStr shaders = "sound/minemonster.sndshd";
	if ( fileSystem->ReadFile( def, NULL ) >= 0 || fileSystem->ReadFile( def + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( shaders, NULL ) >= 0 || fileSystem->ReadFile( shaders + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 Mine Monster bundle already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idStr		  out;
	idStr		  sounds;
	idList<idStr> owned;
	const bool	  ok = BuildMineMonster( base, assets, out, sounds, owned ) && BuildGlider( base, assets, out, owned );
	assets.Close( );
	if ( ok && PublishGeneratedFile( shaders, sounds.c_str( ), sounds.Length( ) ) ) {
		owned.Append( shaders );
		if ( PublishGeneratedFile( def, out.c_str( ), out.Length( ) ) ) {
			common->Printf( "jkxQ3Convert: exported Mine Monster profile, model, motions and sounds\n" );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 Mine Monster bundle failed; incomplete owned outputs removed" );
}
