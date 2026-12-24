// Register the movement subset independently of individual campaign maps.
static bool MovementSample( assetSet_t &assets, const idStr &title, const idStr &source, idStr &sounds,
							const char *prefix = "" ) {
	idFile_Memory audio;
	idStr		  leaf = source;
	leaf.StripPath( );
	leaf.SetFileExtension( "wav" );
	const idStr sample = "sound/" + title + "/movement/" + prefix + leaf;
	if ( !BuildCampaignSound( assets, source, audio ) || !WriteAsset( sample, audio.GetDataPtr( ), audio.Length( ) ) ) {
		common->Warning( "jkxQ3Convert: cannot publish %s", source.c_str( ) );
		return false;
	}
	sounds += sample + "\n";
	return true;
}

static bool MovementEffect( assetSet_t &assets, const idStr &title, const char *name, const image_t *media, int count,
							idStr &sounds, idStr &materials ) {
	idList<byte> data;
	const idStr	 path = va( "effects/%s.efx", name );
	if ( !Source( assets, path, data ) ) {
		return false;
	}
	idLexer lex( ( const char * )data.Ptr( ), data.Num( ) - 1, path, lexerFlags );
	idStr	leaf = name;
	leaf.StripPath( );
	const idStr shader = title + "/movement/" + leaf;
	const idStr effect = "effects/" + shader;
	idStr		output = "effect " + effect + "\n{\nsize 512\n";
	int			index  = 0;
	bool		sound  = false;
	idToken		token;
	while ( lex.ReadToken( &token ) ) {
		if ( !index && !token.Icmp( "repeatDelay" ) ) {
			// One-shot effect. No fx_runner to schedule another pulse.
			lex.ParseInt( );
		} else if ( !token.Icmp( "Sound" ) ) {
			if ( sound || !lex.ExpectTokenString( "{" ) || !lex.ExpectTokenString( "sounds" ) ||
				 !lex.ExpectTokenString( "[" ) ) {
				return false;
			}
			sounds += shader + "\n{\nminDistance 40\nmaxDistance 600\n";
			while ( lex.ReadToken( &token ) && token != "]" ) {
				if ( token.Find( "sound/player/" ) != 0 || !MovementSample( assets, title, token, sounds ) ) {
					return false;
				}
				sound = true;
			}
			if ( !sound || token != "]" || !lex.ExpectTokenString( "}" ) ) {
				return false;
			}
			sounds += "}\n";
			output += "sound \"impact\" { soundShader \"" + shader + "\" }\n";
		} else {
			const bool tail = !token.Icmp( "Tail" );
			const bool line = !token.Icmp( "Line" );
			if ( ( !tail && !line && token.Icmp( "Particle" ) ) ||
				 !Particle( lex, leaf, index, output, 0, tail || line, media, count, false, &materials, false, tail,
							NULL, title ) ) {
				common->Warning( "jkxQ3Convert: unsupported %s component %d", path.c_str( ), index );
				return false;
			}
			++index;
		}
	}
	// Only drops and liquid impacts include a Sound component. Foot
	// contacts use the actor's per-material walk/run sample instead.
	const bool step = leaf == "sand" || leaf == "mud" || leaf == "snow" || leaf == "gravel";
	return index && ( step != sound ) && WriteText( effect + ".fx", output + "}\n" );
}

// The campaign and arena HUDs register the same weapon image with a "_na"
// suffix. Academy's Classic HUD already exports every entry except the saber.
static bool WeaponFeedback( assetSet_t &assets, const idStr &title, idStr &sounds, idStr &materials ) {
	sounds += title + "/noammo\n{\nglobal\n";
	if ( !MovementSample( assets, title, "sound/weapons/noammo.wav", sounds ) ) {
		return false;
	}
	sounds += "}\n";
	const char *icons[] = { "lightsaber", "stunbaton", "briar", "blaster", "disruptor", "bowcaster", "repeater",
							"demp2", "flechette", "merrsonn", "thermal", "tripmine", "detpack" };
	for ( const char *icon : icons ) {
		const idStr leaf = va( "w_icon_%s_na", icon );
		const idStr path = "textures/" + title + "/classic/" + leaf + ".tga";
		if ( !CopyImage( assets, "gfx/hud/" + leaf + ".tga", path ) ) {
			return false;
		}
		materials += title + "/classic/" + leaf + "\n{\nnoShadows\n{\nblend blend\nclamp\nmap " + path +
					 "\ncolored\n}\n}\n";
		if ( title == "jk3" ) {
			break;
		}
	}
	return true;
}

bool ExportMovementMedia( assetSet_t &assets, bool academy ) {
	const idStr	  title = academy ? "jk3" : "jk2";
	idStr		  materials;
	idStr		  sounds;
	const image_t media[] = { { "gfx/effects/water_splash", "gfx/effects/water_splash.jpg" },
							  { "gfx/misc/steam2", "gfx/misc/steam2.jpg" },
							  { "gfx/misc/steam", "gfx/misc/steam.jpg" },
							  { "gfx/misc/spark", "gfx/misc/spark.jpg" },
							  { "gfx/effects/lava", "gfx/effects/lava.tga" },
							  { "gfx/effects/lava2", "gfx/effects/lava2.tga" },
							  { "gfx/effects/bp_blob", "gfx/effects/bp_blob.png" },
							  { "gfx/effects/jk_mist", "gfx/effects/jk_mist.jpg" },
							  { "gfx/effects/jk_terra_chunk2", "gfx/effects/jk_terra_chunk2.png" },
							  { "gfx/effects/specs", "gfx/effects/specs.jpg" },
							  { "gfx/effects/bp_smoke01", "gfx/effects/bp_smoke01.png" },
							  { "gfx/effects/bp_smoke02", "gfx/effects/bp_smoke02.png" },
							  { "gfx/effects/jk_dirt_grey", "gfx/effects/jk_dirt_grey.png" },
							  { "gfx/effects/jk_smoke5", "gfx/effects/jk_smoke5.png" } };
	const int	  count	  = academy ? sizeof( media ) / sizeof( media[ 0 ] ) : 2;
	for ( int i = 0; i < count; ++i ) {
		idStr material = media[ i ].shader;
		material.StripPath( );
		idStr leaf = media[ i ].source;
		leaf.StripPath( );
		const idStr path = "textures/" + title + "/movement/" + leaf;
		if ( !CopyImage( assets, media[ i ].source, path ) ) {
			return false;
		}
		materials += title + "/movement/" + material + "\n{\ntranslucent\nnoShadows\ntwoSided\n{\nblend ";
		materials += leaf.Find( ".jpg" ) >= 0 ? "add" : "blend";
		materials += "\nmap " + path + "\nclamp\nvertexColor\n}\n}\n";
	}
	// gfx.shader distinguishes the additive surface wake from the
	// alpha-blended contact mark. Both consumers provide vertex colour.
	const idStr contact = "textures/" + title + "/movement/";
	if ( !CopyImage( assets, "gfx/damage/shadow.tga", contact + "shadow.tga" ) ||
		 !CopyImage( assets, "gfx/misc/splash.jpg", contact + "splash.jpg" ) ) {
		return false;
	}
	materials +=
		title +
		"/actor/markShadow\n{\ntranslucent\nnoShadows\nnoImpact\ntwoSided\npolygonOffset\n{\nblend blend\nmap " +
		contact + "shadow.tga\nclamp\nvertexColor\n}\n}\n";
	materials += title + "/actor/wake\n{\ntranslucent\nnoShadows\nnoImpact\ntwoSided\n{\nblend add\nmap " + contact +
				 "splash.jpg\nclamp\nvertexColor\n}\n}\n";
	if ( academy ) {
		// Academy decals.shader mirrors the right print for the left foot.
		// Keep the normal and heavy tread images independent.
		const char *weights[] = { "", "heavy_" };
		for ( const char *weight : weights ) {
			const idStr stem  = idStr( "footstep_" ) + weight;
			const idStr image = stem + "r.tga";
			const idStr path  = "textures/" + title + "/movement/" + image;
			if ( !CopyImage( assets, idStr( "gfx/decals/steps/" ) + image, path ) ) {
				return false;
			}
			for ( int i = 0; i < 2; ++i ) {
				materials += title + "/movement/" + stem + ( i ? "r" : "l" );
				materials +=
					"\n{\ntranslucent\nnoShadows\ntwoSided\npolygonOffset\ndecalInfo 10\n{\nblend blend\nmap " + path;
				materials += "\nclamp\nvertexColor\n";
				if ( !i ) {
					materials += "centerScale -1, 1\n";
				}
				materials += "}\n}\n";
			}
		}
	}
	const char *effects[] = { academy ? "env/water_impact" : "water_impact",
							  "env/lava_splash",
							  "env/acid_splash",
							  "materials/dirt_large",
							  "materials/gravel_large",
							  "materials/mud_large",
							  "materials/sand_large",
							  "materials/snow_large",
							  "materials/gravel",
							  "materials/snow",
							  "materials/sand",
							  "materials/mud" };
	for ( const char *effect : effects ) {
		if ( !MovementEffect( assets, title, effect, media, count, sounds, materials ) ) {
			return false;
		}
		if ( !academy ) {
			break;
		}
	}
	const char *cues[] = { "watr_in",  "watr_out", "watr_un", "fry", "gurp1", "gurp2", "gasp",
						   "muckexit", "inlava",   "hacking", "supp_healed", "supp_supplied" };
	for ( const char *cue : cues ) {
		const bool gasp = !idStr::Cmp( cue, "gasp" );
		if ( gasp && academy ) {
			continue;
		}
		const bool loop = !idStr::Cmp( cue, "fry" ) || !idStr::Cmp( cue, "hacking" ) || !idStr::Cmpn( cue, "supp_", 5 );
		sounds += title + "/movement/" + cue + "\n{\nminDistance 40\nmaxDistance 600\n";
		if ( loop ) {
			sounds += "looping\n";
		}
		const idStr source = gasp ? "sound/chars/kyle/misc/gasp.mp3" : va( "sound/player/%s.wav", cue );
		if ( !MovementSample( assets, title, source, sounds ) ) {
			return false;
		}
		sounds += "}\n";
		if ( gasp ) {
			break;
		}
	}
	const char *voices[] = { "kyle", "jaden_fmle", "jaden_male" };
	const char *underwater[] = { "gurp1", "gurp2", "drown" };
	for ( const char *voice : voices ) {
		if ( academy == ( !idStr::Cmp( voice, "kyle" ) ) ) {
			continue;
		}
		const idStr prefix = idStr( voice ) + "_";
		for ( const char *cue : underwater ) {
			const idStr source = va( "sound/chars/%s/misc/%s.mp3", voice, cue );
			sounds += title + "/movement/" + prefix + cue + "\n{\nminDistance 40\nmaxDistance 600\n";
			if ( !MovementSample( assets, title, source, sounds, prefix ) ) {
				return false;
			}
			sounds += "}\n";
		}
	}
	{
		const char *outcast[] = { "stone_step", "metal_step", "water_run", "water_walk", "water_wade_0" };
		const char *groups[]  = { "pipe_step", "pipe_run",	"grass_step", "grass_run",	 "dirt_step",
								  "dirt_run",  "sand_walk", "sand_run",	  "gravel_walk", "gravel_run",
								  "snow_step", "snow_run",	"mud_walk",	  "mud_run" };
		const int	total =
			academy ? sizeof( groups ) / sizeof( groups[ 0 ] ) : sizeof( outcast ) / sizeof( outcast[ 0 ] );
		for ( int i = 0; i < total; ++i ) {
			const char *group = academy ? groups[ i ] : outcast[ i ];
			sounds += title + va( "/steps/%s\n{\nminDistance 40\nmaxDistance 600\n", group );
			for ( int n = 1; n <= 4; ++n ) {
				if ( !MovementSample( assets, title, va( "sound/player/footsteps/%s%d.mp3", group, n ), sounds ) ) {
					return false;
				}
			}
			sounds += "}\n";
		}
	}
	if ( !academy ) {
		// CG_EntityEvent distinguishes the impact sample from Kyle's
		// custom voice. Both source files have the same leaf name.
		sounds += "jk2/movement/land1\n{\nminDistance 40\nmaxDistance 600\n";
		if ( !MovementSample( assets, title, "sound/player/land1.wav", sounds ) ) {
			return false;
		}
		sounds += "}\n";
		const char *impacts[] = { "sound/player/fallsplat.wav", "sound/movers/objects/objecthit.wav" };
		for ( const char *impact : impacts ) {
			idStr leaf = impact;
			leaf.StripPath( );
			leaf.StripFileExtension( );
			sounds += va( "jk2/movement/%s\n{\nminDistance 40\nmaxDistance 600\n", leaf.c_str( ) );
			if ( !MovementSample( assets, title, impact, sounds ) ) {
				return false;
			}
			sounds += "}\n";
		}
		const char *voices[] = { "land1", "pain100", "jump1" };
		for ( const char *voice : voices ) {
			sounds += va( "jk2/movement/kyle_%s\n{\nminDistance 40\nmaxDistance 600\n", voice );
			if ( !MovementSample( assets, title, va( "sound/chars/kyle/misc/%s.mp3", voice ), sounds, "kyle_" ) ) {
				return false;
			}
			sounds += "}\n";
		}
	}
	return WeaponFeedback( assets, title, sounds, materials ) &&
		   WriteText( "materials/" + title + "_movement.mtr", materials ) &&
		   WriteText( "sound/" + title + "_movement.sndshd", sounds );
}
