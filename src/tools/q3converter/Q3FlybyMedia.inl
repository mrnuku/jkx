// Tie fighters and bombers share fighter_explosion2. The Academy release
// moved it into explosions/ without changing the stages. Keep the EFX
// crash sound distinct from the explicit TIEexplode death sample.
struct flybyMedia_t {
	assetSet_t	  &assets;
	uint64_t	  &work;
	uint64_t	  &output;
	idList<idStr> &owned;
	idStr		   root;
	idStr		   sounds;
	idStr		   materials;
	idStr		   effects;

	bool Image( const char *suffix, const char *member, bool alpha = false ) {
		return PanelImage( assets, root, suffix, member, alpha ? "blend" : "add", "vertexColor", materials, work,
						   output, owned );
	}

	bool Audio( const char *suffix, const char *member, bool loop = false ) {
		return TurretSound( assets, root + suffix, member, loop, sounds, work, output, owned );
	}

	// These BSE templates depend on the layout of the three retail EFX
	// graphs. Verify their references before interpreting the stages.
	bool Effect( const char *member, const char *const *references, int count ) {
		assetReference_t source;
		idList<byte>	 bytes;
		if ( !assets.Find( member, source ) || !assets.Read( source, bytes, 64u * 1024u ) ||
			 assets.Diagnostic( ).references + uint64_t( bytes.Num( ) ) > work ) {
			return false;
		}
		work -= assets.Diagnostic( ).references + uint64_t( bytes.Num( ) );
		bytes.Append( 0 );
		idLexer lex( LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS | LEXFL_NOFATALERRORS );
		if ( !lex.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, source.name ) ) {
			return false;
		}
		idToken token;
		int		index = 0;
		while ( lex.ReadToken( &token ) ) {
			if ( token != "[" ) {
				continue;
			}
			idStr paths[ 4 ];
			int	  entries;
			if ( !ReadRavenList( lex, paths, 4, entries ) || !entries ) {
				return false;
			}
			for ( int i = 0; i < entries; ++i ) {
				if ( index >= count || paths[ i ].Icmp( references[ index ] ) ) {
					return false;
				}
				++index;
			}
		}
		return !lex.HadError( ) && index == count;
	}

	bool Publish( bool arenaSounds = false ) const {
		idStr soundFile = root;
		if ( arenaSounds ) {
			// Only the top-level sound folder registers declarations.
			// Keep the shader keys and WAV paths unchanged for network play.
			soundFile.Replace( "/", "_" );
		}
		return PublishSceneMedia( "materials/" + root + ".mtr", materials.c_str( ), materials.Length( ), output,
								  owned ) &&
			   ( sounds.IsEmpty( ) || PublishSceneMedia( "sound/" + soundFile + ".sndshd", sounds.c_str( ),
														 sounds.Length( ), output, owned ) ) &&
			   PublishSceneMedia( "effects/" + root + ".fx", effects.c_str( ), effects.Length( ), output, owned );
	}
};

static bool FlybyExplosion( flybyMedia_t &media, const char *base, bool breakSound );
static bool BomberEffects( flybyMedia_t &media, int &repeatDelay );

static bool FlybyAttackMedia( flybyMedia_t &media, const idStr &name, idStr &def ) {
	// Outcast's automatic fire is WP_BLASTER. Only Academy's use callback
	// fires a pair of green WP_TIE_FIGHTER bolts. It has no impact EFX.
	if ( outputNamespace.academy ) {
		const idStr profile = name + "_pair";
		if ( !PanelBoltJK3( media.assets, media.root + "_pair", profile, media.materials, media.work, media.output,
							media.owned ) ) {
			return false;
		}
		def += "\"def_projectile_pair\" \"" + name + "_shot\"\n}\nentityDef " + name +
			   "_shot\n{\n\"inherit\" \"flyby_shot\"\n\"def_bolt\" \"" + profile +
			   "_bolt\"\n\"fx_impact\" \"\"\n\"velocity\" \"3000 0 0\"\n";
		return true;
	}
	for ( int i = 1; i <= 8; ++i ) {
		const idStr key	   = i <= 5 ? va( "pass%d", i ) : va( "fire%d", i - 5 );
		const idStr suffix = "_" + key;
		const idStr sample = i <= 5 ? va( "tiepass%d", i ) : i == 6 ? "tie_fire" : va( "tie_fire%d", i - 5 );
		if ( !media.Audio( suffix, "sound/weapons/tie_fighter/" + sample + ".wav" ) ) {
			return false;
		}
		def += "\"snd_" + key + "\" \"sound/" + media.root + suffix + "\"\n";
	}
	def += "\"def_projectile\" \"" + name + "_shot\"\n}\nentityDef " + name +
		   "_shot\n{\n\"inherit\" \"flyby_shot\"\n\"def_bolt\" \"bolt_e11\"\n\"fx_impact\" "
		   "\"effects/blaster_wall_sparks\"\n";
	return true;
}

static bool ExportMeleeImpacts( flybyMedia_t &media, bool punch ) {
	idList<idStr> samples;
	if ( !BuildObjectImpactEffects( media.assets, media.root, media.effects, media.materials, samples, media.work,
									punch ) ) {
		return false;
	}
	const idStr shader = "sound/" + media.root + ( punch ? "/punch" : "/kick" );
	media.sounds += shader + "\n{\n" + RavenSoundRange( true, false );
	for ( int i = 0; i < samples.Num( ); ++i ) {
		assetReference_t source;
		idStr			 path;
		if ( !ResolveIcarusSound( media.assets, samples[ i ], source ) ||
			 !BindRetailSound( media.assets, source, path, media.owned, 1024u * 1024u, &media.output, &media.work ) ) {
			return false;
		}
		media.sounds += path + "\n";
	}
	media.sounds += "}\n";
	return true;
}

static bool ExportPunchImpacts( assetSet_t &assets ) {
	uint64_t	  work	 = bspSettings_t( ).maximumReferences;
	uint64_t	  output = 8u * 1024u * 1024u;
	idList<idStr> owned;
	flybyMedia_t  media = { assets, work, output, owned, idStr( outputNamespace.assets ) + "/melee", "", "", "" };
	// G_RunObject and saber kicks share the same two retail graphs.
	// Keep them available on maps without any throwable scenery.
	if ( !media.Image( "/steam", "gfx/misc/steam.jpg" ) || !ExportMeleeImpacts( media, true ) ||
		 !ExportMeleeImpacts( media, false ) || !media.Publish( true ) ) {
		for ( int i = 0; i < owned.Num( ); ++i ) {
			fileSystem->RemoveFileChecked( owned[ i ] );
		}
		return false;
	}
	return true;
}

static bool ExportObjectImpacts( const char *scene, assetSet_t &assets, uint64_t &work, uint64_t &output,
								 idList<idStr> &owned, idStr &root, bool &hurt ) {
	root			   = idStr( outputNamespace.assets ) + "/" + scene + "_objects";
	flybyMedia_t media = { assets, work, output, owned, root, "", "", "" };
	if ( !media.Audio( "/hit", "sound/movers/objects/objecthit.wav" ) ||
		 !media.Audio( "/break", "sound/movers/objects/objectbreak.wav" ) ) {
		return false;
	}
	if ( !outputNamespace.academy ) {
		// Outcast asks for objectHurt on damageable hits, but ships no sample.
		assetReference_t optional;
		hurt = assets.Find( "sound/movers/objects/objecthurt.wav", optional );
		if ( hurt && !media.Audio( "/hurt", "sound/movers/objects/objecthurt.wav" ) ) {
			return false;
		}
	} else if ( !media.Audio( "/heavy", "sound/movers/objects/objecthitheavy.wav" ) ) {
		return false;
	}
	return PublishSceneMedia( "sound/" + root + ".sndshd", media.sounds.c_str( ), media.sounds.Length( ), output,
							  owned );
}

static bool ExportFlybyMedia( const entityView_t &entities, const char *base, const char *scene, assetSet_t &assets,
							  uint64_t held, uint64_t &work, uint64_t &output, idList<idStr> &owned,
							  campaignRunners_t &campaign ) {
	bool escort	 = false;
	bool fighter = false;
	bool bomber	 = false;
	bool train	 = false;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const flybyKind_t kind = FlybyKind( entities, i, outputNamespace.academy );
		escort |= kind == FLYBY_ESCORT;
		fighter |= kind == FLYBY_FIGHTER;
		bomber |= kind == FLYBY_BOMBER;
	}
	bool impacts = bomber;
	for ( int i = 0; i < campaign.entries.Num( ); ++i ) {
		const mapScriptRunner_t &runner = campaign.entries[ i ];
		impacts |= runner.throwGravity || runner.throwTarget[ 0 ];
		train |= runner.brushTrain && FighterTrain( entities, runner.sourceEntity );
	}
	if ( impacts &&
		 !ExportObjectImpacts( scene, assets, work, output, owned, campaign.objectImpactRoot, campaign.objectHurt ) ) {
		common->Warning( "jkxQ3Convert: could not bind object impacts in '%s'", scene );
		return false;
	}
	if ( !fighter && !bomber && !train && !escort ) {
		return true;
	}
	mapScriptRunner_t pose = { };
	for ( int axis = 0; axis < 3; ++axis ) {
		pose.placedScale[ axis ] = 1;
	}
	if ( escort ) {
		const placedMd3Export_t placed = { pose, assets, held + PathMemory( owned ), work, output };
		const idStr				stem   = idStr( scene ) + "_escort";
		if ( !ExportStaticMd3( base, "models/map_objects/ships/x_wing.md3", stem, &owned, NULL, &placed ) ) {
			return false;
		}
		if ( !fighter && !bomber && !train ) {
			return true;
		}
	}
	const idStr				root   = idStr( outputNamespace.assets ) + "/" + scene + "_flyby";
	flybyMedia_t			media  = { assets, work, output, owned, root, "", "", "" };
	const bool				flyby  = fighter || bomber;
	// Academy's destructive fighter and bomber set EF_LESS_ATTEN on
	// their engine loop. The attack and destruction cues stay separate.
	int			trailDelay = 0;
	const idStr loop = "sound/vehicles/tie-bomber/loop.wav";
	if ( !FlybyExplosion( media, base, flyby ) ||
		 ( outputNamespace.academy && flyby &&
		   !RunnerAudio( assets, root + "_loop", &loop, 1, false, true, media.sounds, work, output, owned, true ) ) ||
		 ( bomber && !BomberEffects( media, trailDelay ) ) ) {
		common->Warning( "jkxQ3Convert: could not bind flyby effects in '%s'", scene );
		return false;
	}
	for ( int i = 0; i < 2; ++i ) {
		if ( i ? !bomber : !( fighter || train ) ) {
			continue;
		}
		const char *member = i ? "models/map_objects/ships/tie_bomber.md3" : "models/map_objects/ships/tie_fighter.md3";
		const idStr stem   = idStr( scene ) + ( i ? "_bomber" : "_fighter" );
		const idStr name   = idStr( outputNamespace.assets ) + "_" + stem;
		const placedMd3Export_t placed = { pose, assets, held + PathMemory( owned ), work, output };
		if ( !ExportStaticMd3( base, member, stem, &owned, NULL, &placed ) ) {
			return false;
		}
		idStr def =
			"entityDef " + name + "_binding\n{\n\"model\" \"" + outputNamespace.Assets( "models" ) + stem + ".lwo\"\n";
		// func_train_die plays the shared explosion graph, without the
		// breakable ship's separate sound, looping engine or attack assets.
		if ( i || fighter ) {
			def += "\"snd_break\" \"sound/" + root + "_explode\"\n";
		}
		def += "\"fx_break\" \"effects/" + root + "_break\"\n";
		if ( outputNamespace.academy && ( i || fighter ) ) {
			def += "\"snd_loop\" \"sound/" + root + "_loop\"\n";
		}
		if ( i ) {
			def += va( "\"bombTrailDelay\" \"%d\"\n", trailDelay );
			def += "\"fx_bomb_falling\" \"effects/" + root + "_falling\"\n\"fx_bomb_explode\" \"effects/" + root +
				   "_bomb\"\n";
		} else if ( fighter && !FlybyAttackMedia( media, name, def ) ) {
			return false;
		}
		def += "}\n";
		if ( !PublishSceneMedia( "def/" + name + ".def", def.c_str( ), def.Length( ), output, owned ) ) {
			return false;
		}
	}
	// Native sound declarations are only discovered directly under sound/.
	return media.Publish( true );
}
