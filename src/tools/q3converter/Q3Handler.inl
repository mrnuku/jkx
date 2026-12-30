// Copyright (C) 2026 JKX
// Handler versions describe product semantics, independent of the client
// build. Bump only the affected rows when an exporter changes its output.
enum class productFamily_t {
	IMAGE,
	MATERIAL,
	MODEL,
	AUDIO,
	GAMEPLAY,
	SCENE,
	BINDING,
	COMPILED,
	PBR
};

struct productHandler_t {
	const char	   *name;
	int				version;
	productFamily_t family;
};

static const productHandler_t handlerVersions[] = { { "jpeg", 1, productFamily_t::IMAGE },
													{ "png", 1, productFamily_t::IMAGE },
													{ "tga", 1, productFamily_t::IMAGE },
													{ "material_stages", 4, productFamily_t::MATERIAL },
													{ "md3", 2, productFamily_t::MODEL },
													{ "ghoul_mesh", 1, productFamily_t::MODEL },
													{ "ghoul_animation", 1, productFamily_t::MODEL },
													{ "surface_bindings", 1, productFamily_t::MODEL },
													{ "character_profile", 1, productFamily_t::MODEL },
													{ "clip_table", 1, productFamily_t::MODEL },
													{ "clip_events", 1, productFamily_t::MODEL },
													{ "wave_pcm", 1, productFamily_t::AUDIO },
													{ "decode_mp3", 1, productFamily_t::AUDIO },
													{ "dynamic_music", 2, productFamily_t::AUDIO },
													{ "sound_sets", 1, productFamily_t::AUDIO },
													{ "roq", 1, productFamily_t::AUDIO },
													{ "arsenal_table", 2, productFamily_t::GAMEPLAY },
													{ "npc_profiles", 2, productFamily_t::GAMEPLAY },
													{ "arena_list", 1, productFamily_t::GAMEPLAY },
													{ "bot_list", 1, productFamily_t::GAMEPLAY },
													{ "ui_data", 1, productFamily_t::GAMEPLAY },
													{ "glyph_table", 1, productFamily_t::GAMEPLAY },
													{ "effect_graph", 1, productFamily_t::GAMEPLAY },
													{ "icarus", 7, productFamily_t::GAMEPLAY },
													{ "roff", 1, productFamily_t::GAMEPLAY },
													{ "string_package", 1, productFamily_t::GAMEPLAY },
													{ "string_table", 1, productFamily_t::GAMEPLAY },
													{ "font_metrics", 2, productFamily_t::GAMEPLAY },
													{ "menu_layout", 3, productFamily_t::GAMEPLAY },
													{ "saber_profile", 1, productFamily_t::GAMEPLAY },
													{ "vehicle_profile", 1, productFamily_t::GAMEPLAY },
													{ "vehicle_weapon", 1, productFamily_t::GAMEPLAY },
													{ "siege_objectives", 1, productFamily_t::GAMEPLAY },
													{ "siege_class", 1, productFamily_t::GAMEPLAY },
													{ "siege_team", 1, productFamily_t::GAMEPLAY },
													{ "arena_modes", 1, productFamily_t::GAMEPLAY },
													{ "force_preset", 1, productFamily_t::GAMEPLAY },
													{ "bot_personality", 1, productFamily_t::GAMEPLAY },
													{ "bot_routes", 1, productFamily_t::GAMEPLAY },
													{ "npc_routes", 1, productFamily_t::GAMEPLAY },
													{ "pit", 7, productFamily_t::SCENE },
													{ "yavin1b", 15, productFamily_t::SCENE },
													{ "yavin1", 14, productFamily_t::SCENE },
													{ "standalone_post", 24, productFamily_t::SCENE },
													{ "standalone_pit2", 5, productFamily_t::SCENE },
													{ "base", 12, productFamily_t::SCENE },
													{ "academy1", 12, productFamily_t::SCENE },
													{ "brush_world", 4, productFamily_t::SCENE },
													{ "arena", 7, productFamily_t::SCENE },
													{ "bind_shader", 1, productFamily_t::BINDING },
													{ "dmap", 2, productFamily_t::COMPILED },
													{ "pbr", 1, productFamily_t::PBR } };

static const productHandler_t *FindHandler( const char *name ) {
	if ( name ) {
		for ( const productHandler_t &handler : handlerVersions ) {
			if ( !idStr::Cmp( handler.name, name ) ) {
				return &handler;
			}
		}
	}
	return NULL;
}

static int HandlerVersion( const char *handler ) {
	const productHandler_t *entry = FindHandler( handler );
	return entry ? entry->version : 0;
}

static const int commonBankVersion = 5;
static const int mapBankVersion	   = 7;

// Each campaign has its own declarations and cached scenes. Keep the
// two versions independent when changing title-specific actor banks.
static int CampaignVersion( const char *title ) {
	return !idStr::Icmp( title, "jk2" ) ? 40 : 39;
}

// Compare the export contract without retail files. Individual product
// fingerprints still decide which volumes the worker must actually replace.
idStr InstallationVersion( const char *title ) {
	idStr contract = va( "%s %d %d %d\n", title, commonBankVersion, mapBankVersion, CampaignVersion( title ) );
	for ( const productHandler_t &handler : handlerVersions ) {
		if ( handler.family != productFamily_t::PBR && handler.family != productFamily_t::COMPILED &&
			 handler.family != productFamily_t::SCENE ) {
			contract += va( "%s %d\n", handler.name, handler.version );
		}
	}
	for ( int i = 0; i < MapCount( ); ++i ) {
		const mapEntry_t &map = MapEntry( i );
		if ( !idStr::Cmpn( map.id, title, 3 ) && FindInstalledMap( map.id ) ) {
			mapRules_t rules;
			if ( !ReadMapRules( map.id, rules ) ) {
				return "";
			}
			contract += rules.digest + "\n";
			contract += va( "%s %s %s %s %s %d %d\n", map.id, map.source, map.modes, map.options, map.lighting,
							int( map.derived ), HandlerVersion( map.options ) );
		}
	}
	char digest[ 65 ];
	HashSourceBytes( reinterpret_cast<const byte *>( contract.c_str( ) ), contract.Length( ), digest );
	return digest;
}

static idStr MapProductOwner( const char *title, const conversionJob_t &job, productFamily_t family ) {
	const bool	compiled = family == productFamily_t::COMPILED;
	const bool	binding	 = family == productFamily_t::BINDING;
	const char *prefix	 = binding ? "material/maps/" : "maps/";
	const int	length	 = idStr::Length( prefix );
	if ( job.output.Cmpn( prefix, length ) ) {
		return "";
	}
	const char *id = job.output.c_str( ) + length;
	for ( int i = 0; i < MapCount( ); ++i ) {
		const mapEntry_t &map  = MapEntry( i );
		const int		  size = idStr::Length( map.id );
		if ( idStr::Cmpn( map.id, title, 3 ) || idStr::Cmpn( id, map.id, size ) ) {
			continue;
		}
		const char *tail = id + size;
		if ( binding ) {
			// Material bindings use material/maps/<title>/<stem>.map/<shader index>.
			if ( idStr::Cmpn( tail, ".map/", 5 ) || !tail[ 5 ] || tail[ 5 + strspn( tail + 5, "0123456789" ) ] ) {
				continue;
			}
		} else if ( idStr::Cmp( tail, compiled ? ".proc" : ".map" ) || ( !compiled && job.handler != map.options ) ) {
			continue;
		}
		if ( compiled ) {
			return idStr( "compiled_" ) + title + "_" + ( map.id + 4 );
		}
		return idStr( "maps_" ) + title;
	}
	return "";
}

static idStr ProductOwner( const char *title, const conversionJob_t &job ) {
	const productHandler_t *handler = FindHandler( job.handler );
	if ( !handler || !title || ( idStr::Cmp( title, "jk2" ) && idStr::Cmp( title, "jk3" ) ) ) {
		return "";
	}
	const productFamily_t family = handler->family;
	if ( family == productFamily_t::SCENE || family == productFamily_t::BINDING ||
		 family == productFamily_t::COMPILED ) {
		return MapProductOwner( title, job, family );
	}
	const bool pbr = family == productFamily_t::PBR;
	if ( pbr && job.output.Cmpn( "pbr/", 4 ) ) {
		return "";
	}
	const char *key = job.output.c_str( ) + ( pbr ? 4 : 0 );
	// SharedSource has already checked the bytes. A shader consuming the
	// same image must retain its own title's material decisions.
	if ( !idStr::Cmpn( key, "textures/jkx/", 13 ) && key[ 13 ] ) {
		if ( pbr ) {
			return "pbr_jkx";
		}
		return family == productFamily_t::IMAGE ? "assets_jkx0" : "";
	}
	if ( idStr::Cmpn( key, title, 3 ) || key[ 3 ] != '/' || !key[ 4 ] ) {
		return "";
	}
	const idStr assets = idStr( "assets_" ) + title;
	switch ( family ) {
		case productFamily_t::IMAGE:
		case productFamily_t::MATERIAL:
			return assets + "0";
		case productFamily_t::MODEL:
			return assets + "1";
		case productFamily_t::AUDIO:
			return assets + "2";
		case productFamily_t::GAMEPLAY:
			return assets + "3";
		case productFamily_t::PBR:
			return idStr( "pbr_" ) + title;
		default:
			return "";
	}
}

static bool TestHandlers( ) {
	for ( const productHandler_t &handler : handlerVersions ) {
		if ( handler.version <= 0 || FindHandler( handler.name ) != &handler ) {
			return false;
		}
	}
	for ( int i = 0; i < MapCount( ); ++i ) {
		const productHandler_t *handler = FindHandler( MapEntry( i ).options );
		if ( !handler || handler->family != productFamily_t::SCENE ) {
			return false;
		}
	}

	struct handlerTest_t {
		const char *title;
		const char *handler;
		const char *output;
		const char *owner;
	};

	const handlerTest_t cases[] = { { "jk2", "jpeg", "textures/jkx/sky.jpg", "assets_jkx0" },
									{ "jk3", "pbr", "pbr/textures/jkx/sky.jpg", "pbr_jkx" },
									{ "jk3", "pbr", "pbr/jk3/textures/sky.jpg", "pbr_jk3" },
									{ "jk3", "material_stages", "jk3/shaders/sky.shader", "assets_jk30" },
									{ "jk2", "md3", "jk2/models/droid.md3", "assets_jk21" },
									{ "jk2", "wave_pcm", "jk2/sound/pain.wav", "assets_jk22" },
									{ "jk3", "icarus", "jk3/scripts/test.ibi", "assets_jk33" },
									{ "jk2", "pit", "maps/jk2/pit.map", "maps_jk2" },
									{ "jk2", "bind_shader", "material/maps/jk2/pit.map/4", "maps_jk2" },
									{ "jk3", "yavin1", "maps/jk3/yavin1.map", "maps_jk3" },
									{ "jk3", "bind_shader", "material/maps/jk3/yavin1b.map/38", "maps_jk3" },
									{ "jk2", "dmap", "maps/jk2/pit2.proc", "compiled_jk2_pit2" },
									{ "jk3", "dmap", "maps/jk2/pit.proc", "" },
									{ "jk2", "jpeg", "jk3/textures/sky.jpg", "" },
									{ "jk2", "bind_shader", "material/maps/jk2/pit.map/", "" },
									{ "jk2", "unknown", "jk2/test", "" } };
	for ( const handlerTest_t &test : cases ) {
		conversionJob_t job;
		job.handler = test.handler;
		job.output	= test.output;
		if ( ProductOwner( test.title, job ) != test.owner ) {
			return false;
		}
	}
	return HandlerVersion( "unknown" ) == 0;
}
