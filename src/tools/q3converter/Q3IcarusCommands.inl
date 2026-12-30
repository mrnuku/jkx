// Copyright (C) 2026 JKX
static void ExportIcarusSound( const char *base, const char *member, const char *stem ) {
	// Animation jobs can reuse the canonical media path, never an arbitrary
	// destination directory supplied by a job or console argument.
	char	   logical[ 512 ];
	const bool normalized = archiveView_t::Normalize( member, logical );
	const bool canonical  = outputNamespace.academy && strchr( stem, '/' );
	if ( canonical ) {
		if ( !normalized || idStr::Cmpn( logical, "sound/", 6 ) ||
			 ( !idStr::CheckExtension( logical, ".mp3" ) && !idStr::CheckExtension( logical, ".wav" ) ) ) {
			common->Warning( "jkxQ3Convert: invalid sound source for canonical output" );
			return;
		}
		char  checked[ 512 ];
		idStr expected = logical + 6;
		expected.StripFileExtension( );
		if ( expected != stem || !archiveView_t::Normalize( stem, checked ) ) {
			common->Warning( "jkxQ3Convert: sound output differs from the retail path" );
			return;
		}
	} else if ( !idGameDirPolicy::IsPortableSegment( stem ) ) {
		common->Warning( "jkxQ3Convert: invalid sound output stem" );
		return;
	}
	assetSet_t		 assets;
	assetReference_t reference;
	const bool		 music = normalized && idStr::Cmpn( logical, "music/", 6 ) == 0 &&
							 ( idStr::CheckExtension( logical, ".mp3" ) || idStr::CheckExtension( logical, ".wav" ) );
	if ( !OpenSources( base, assets ) ||
		 !( ( music || canonical ) ? assets.Find( logical, reference )
								   : ResolveIcarusSound( assets, member, reference ) ) ) {
		common->Warning( "jkxQ3Convert: cannot find retail sound '%s'", member );
		return;
	}
	if ( canonical ) {
		idStr	  wave;
		idStrList owned;
		BindRetailSound( assets, reference, wave, owned, 16u * 1024u * 1024u, NULL, NULL );
		return;
	}
	ExportResolvedSound( assets, reference, outputNamespace.Assets( "sound" ) + stem + ".wav" );
}

static void IcarusMapInfo( const char *base, const char *member ) {
	bspSettings_t  limits;
	const uint64_t scratch = uint64_t( 4096 + 16 ) * sizeof( icarusPath_t ) + icarusView_t::MAX_BYTES + 65536 +
							 uint64_t( ICARUS_SOUND_LIMIT + 16 ) * ( sizeof( icarusSoundEntry_t ) + 192 );
	limits.memoryLimit -= size_t( scratch );
	assetSet_t			 assets;
	assetReference_t	 reference;
	idList<icarusPath_t> scripts;
	uint64_t			 work = limits.maximumReferences;
	if ( !OpenSources( base, assets, limits ) || assets.MemoryBytes( ) >= limits.memoryLimit ) {
		return;
	}
	limits.memoryLimit -= size_t( assets.MemoryBytes( ) );
	int invalid = 0;
	{
		idList<unsigned char> bytes;
		bspView_t			  bsp;
		entityView_t		  entities;
		entitySettings_t	  settings;
		settings.limits = limits;
		if ( !assets.Find( member, reference ) || !assets.Read( reference, bytes, limits.memoryLimit ) ||
			 !bsp.Open( bytes.Ptr( ), bytes.Num( ), limits ) || !entities.Open( bsp, settings ) ) {
			common->Warning( "jkxQ3Convert: cannot read entities for ICARUS map '%s'", member );
			return;
		}
		const uint64_t sourceWork =
			assets.Diagnostic( ).references + bsp.Diagnostic( ).referencesChecked + entities.Diagnostic( ).references;
		if ( sourceWork > work ) {
			common->Warning( "jkxQ3Convert: ICARUS map validation exceeds the work budget" );
			return;
		}
		work -= sourceWork;
		for ( int entity = 0; entity < entities.Count( ); ++entity ) {
			for ( int pairIndex = 0; pairIndex < entities.Entity( entity )->pairCount; ++pairIndex ) {
				if ( work == 0 ) {
					common->Warning( "jkxQ3Convert: ICARUS map entity budget exhausted" );
					return;
				}
				--work;
				const entityPair_t	 *pair	 = entities.Pair( entity, pairIndex );
				const entityString_t &key	 = pair->key;
				const entityString_t  suffix = { key.offset + key.length - 6, 6 };
				if ( key.length < 6 || !entities.Equal( suffix, "script" ) ) {
					continue;
				}
				char value[ 512 ];
				if ( !entities.CopyString( pair->value, value, sizeof( value ) ) ) {
					common->Warning( "jkxQ3Convert: oversized ICARUS reference on entity %d", entity );
					++invalid;
				} else if ( !EnqueueIcarus( value, "entity", entity, scripts, work ) ) {
					++invalid;
				}
			}
		}
	}
	const int			  roots		  = scripts.Num( );
	int					  missing	  = 0;
	int					  decoded	  = 0;
	int					  dynamicRuns = 0;
	int					  translatable = 0;
	int					  soundReferences = 0;
	int					  resolvedSounds  = 0;
	uint64_t			  blocks	  = 0;
	idList<unsigned char> bytes;
	idList<icarusSoundEntry_t> auditSounds;
	campaignSoundContext_t	   soundContext = { assets, "audit", auditSounds };
	for ( int i = 0; i < scripts.Num( ); ++i ) {
		const icarusPath_t script = scripts[ i ];
		if ( !assets.Find( script.name, reference ) ) {
			common->Warning( "jkxQ3Convert: missing ICARUS dependency '%s'", script.name );
			++missing;
			continue;
		}
		if ( !assets.Read( reference, bytes, icarusView_t::MAX_BYTES ) ) {
			common->Warning( "jkxQ3Convert: cannot read ICARUS dependency '%s'", script.name );
			++invalid;
			continue;
		}
		const uint64_t scriptWork = uint64_t( bytes.Num( ) ) + assets.Diagnostic( ).references;
		if ( scriptWork > work ) {
			common->Warning( "jkxQ3Convert: ICARUS graph work budget exhausted at '%s'", script.name );
			return;
		}
		work -= scriptWork;
		icarusView_t view;
		if ( !view.Open( bytes.Ptr( ), bytes.Num( ) ) ) {
			common->Warning( "jkxQ3Convert: invalid ICARUS dependency '%s' (error %d at byte %d)", script.name,
							 int( view.Error( ) ), view.ErrorOffset( ) );
			++invalid;
			continue;
		}
		++decoded;
		blocks += uint64_t( view.Count( ) );
		icarusTranslation_t translation;
		auditSounds.SetNum( 0 );
		if ( WriteIcarusScript( view, "audit", NULL, translation, CollectCampaignScriptSound, &soundContext ) ) {
			++translatable;
			common->Printf( "jkxQ3Convert: ICARUS translatable '%s' (%d sound assets)\n", script.name,
							auditSounds.Num( ) );
		} else {
			common->Printf( "jkxQ3Convert: ICARUS translation blocker '%s' (opcode %u at byte %d)\n", script.name,
							translation.opcode, translation.offset );
		}
		int					offset = icarusView_t::FIRST_INSTRUCTION;
		icarusInstruction_t instruction;
		while ( view.ReadInstruction( offset, instruction ) ) {
			if ( instruction.opcode == ravenIcarus::ID_SET && instruction.memberCount == 2 ) {
				icarusMember_t field;
				icarusMember_t dependency;
				if ( view.ReadMember( instruction, 0, field ) && field.Text( ) != NULL &&
					 idStr::Icmp( field.Text( ), "SET_CINEMATIC_SKIPSCRIPT" ) == 0 &&
					 view.ReadMember( instruction, 1, dependency ) && dependency.Text( ) != NULL &&
					 !EnqueueIcarus( dependency.Text( ), script.name, instruction.offset, scripts, work ) ) {
					return;
				}
			}
			if ( instruction.opcode == ravenIcarus::ID_SOUND ) {
				++soundReferences;
				icarusMember_t	 channel;
				icarusMember_t	 sample;
				assetReference_t sound;
				if ( instruction.memberCount == 2 && view.ReadMember( instruction, 0, channel ) &&
					 view.ReadMember( instruction, 1, sample ) && channel.Text( ) != NULL &&
					 ResolveIcarusSound( assets, sample.Text( ), sound ) ) {
					++resolvedSounds;
					common->Printf( "jkxQ3Convert: ICARUS sound %s:%d -> %s\n", script.name, offset, sound.name );
				} else {
					common->Warning( "jkxQ3Convert: unresolved ICARUS SOUND in '%s' at byte %d", script.name, offset );
				}
			}
			const char *dependency = view.LiteralDependency( instruction );
			if ( dependency != NULL ) {
				if ( !EnqueueIcarus( dependency, script.name, offset, scripts, work ) ) {
					++invalid;
				}
			} else if ( instruction.opcode == ravenIcarus::ID_RUN ) {
				common->Warning( "jkxQ3Convert: unresolved ICARUS RUN in '%s' at byte %d", script.name, offset );
				++dynamicRuns;
			}
			offset = instruction.nextOffset;
		}
	}
	common->Printf( "jkxQ3Convert: ICARUS map '%s': %d roots, %d decoded scripts, %llu blocks, %d missing, "
					"%d invalid, %d unresolved RUN instructions, %d translatable, %d blocked\n",
					member, roots, decoded, static_cast<unsigned long long>( blocks ), missing, invalid, dynamicRuns,
					translatable, decoded - translatable );
	common->Printf( "jkxQ3Convert: ICARUS sounds '%s': %d resolved, %d unresolved\n", member, resolvedSounds,
					soundReferences - resolvedSounds );
}

struct icarusSoundExport_t {
	const assetSet_t		  &assets;
	const char				  *stem;
	idList<icarusSoundEntry_t> entries;
	bool					   linked;
};

static bool CollectIcarusSound( const char *sample, int offset, icarusSoundMode_t mode, char ( &path )[ 128 ],
								void *context ) {
	icarusSoundExport_t &exporter = *static_cast<icarusSoundExport_t *>( context );
	assetReference_t	 reference;
	if ( exporter.entries.Num( ) >= ICARUS_SOUND_LIMIT ) {
		common->Warning( "jkxQ3Convert: ICARUS sound limit (%d) exceeded at byte %d", ICARUS_SOUND_LIMIT, offset );
		return false;
	}
	if ( !ResolveIcarusSound( exporter.assets, sample, reference ) ) {
		if ( MissingIcarusSample( sample, offset, mode, path ) ) {
			return true;
		}
		common->Warning( "jkxQ3Convert: cannot resolve ICARUS sample '%s' at byte %d", sample, offset );
		return false;
	}
	if ( exporter.linked ) {
		// Instruction offsets are local to each source script in the closure.
		idStr::snPrintf( path, sizeof( path ), "%s%s_run_%d", outputNamespace.Assets( "sound" ).c_str( ), exporter.stem,
						 exporter.entries.Num( ) );
	} else {
		idStr::snPrintf( path, sizeof( path ), "%s%s_%d", outputNamespace.Assets( "sound" ).c_str( ), exporter.stem,
						 offset );
	}
	icarusSoundEntry_t entry = { reference, idStr( path ) + ".wav", mode };
	exporter.entries.Append( entry );
	return true;
}

// Index authored exit routes without compiling or publishing campaign geometry.
static bool AuditCampaignExits( assetSet_t &assets, const bspSettings_t &limits ) {
	idList<assetReference_t> maps;
	if ( !assets.List( "maps", ".bsp", maps, limits, true ) ) {
		return false;
	}
	idFileLocal report(
		fileSystem->OpenFileWrite( outputNamespace.academy ? "reports/jk3-exits.tsv" : "reports/jk2-exits.tsv" ) );
	if ( static_cast<idFile *>( report ) == NULL ) {
		return false;
	}
	const char *fields[] = { "targetname", "mapname",	  "target",		"tier_storyinfo", "storyhead",
							 "saber_menu", "weapon_menu", "spawnflags", "usescript" };
	report->Printf( "map\tentity" );
	for ( const char *field : fields ) {
		report->Printf( "\t%s", field );
	}
	report->Printf( "\n" );
	int unavailable = 0;
	int exits		= 0;
	for ( int f = 0; f < maps.Num( ); ++f ) {
		idList<unsigned char> bytes;
		bspView_t			  bsp;
		entityView_t		  entities;
		entitySettings_t	  settings;
		settings.limits = limits;
		if ( !assets.Read( maps[ f ], bytes, limits.memoryLimit ) || !bsp.Open( bytes.Ptr( ), bytes.Num( ), limits ) ||
			 !entities.Open( bsp, settings ) ) {
			++unavailable;
			common->Warning( "ICARUS exit audit cannot read %s", maps[ f ].name );
			continue;
		}
		for ( int i = 0; i < entities.Count( ); ++i ) {
			const entityString_t *type = entities.Find( i, "classname" );
			if ( !type || !entities.Equal( *type, "target_level_change" ) ) {
				continue;
			}
			report->Printf( "%s\t%d", maps[ f ].name, i );
			for ( const char *field : fields ) {
				char value[ 512 ];
				if ( !RunnerText( entities, i, field, value, sizeof( value ) ) ) {
					return false;
				}
				report->Printf( "\t%s", value );
			}
			report->Printf( "\n" );
			++exits;
		}
	}
	common->Printf( "ICARUS campaign maps=%d unavailable=%d exits=%d\n", maps.Num( ), unavailable, exits );
	return report->Sync( );
}

// Probe each effective archive program independently, including programs
// without map runners. A successful dry translation says nothing about runtime assets.
static void IcarusAudit( const char *base ) {
	assetSet_t				 assets;
	idList<assetReference_t> files;
	const bspSettings_t		 limits;
	if ( !OpenSources( base, assets ) || !assets.List( "scripts", ".ibi", files, limits, true ) || !files.Num( ) ) {
		common->Warning( "ICARUS audit cannot enumerate scripts" );
		return;
	}
	if ( !AuditCampaignExits( assets, limits ) ) {
		common->Warning( "Cannot write campaign exits audit" );
		return;
	}
	const char *path = outputNamespace.academy ? "reports/jk3-icarus.tsv" : "reports/jk2-icarus.tsv";
	idFileLocal report( fileSystem->OpenFileWrite( path ) );
	if ( static_cast<idFile *>( report ) == NULL ) {
		common->Warning( "Cannot write %s", path );
		return;
	}
	int translated	 = 0;
	int malformed	 = 0;
	int instructions = 0;
	report->Printf( "kind\tprogram\toffset\topcode\tdependency\toperands\n" );
	for ( int f = 0; f < files.Num( ); ++f ) {
		const assetReference_t &file = files[ f ];
		idList<unsigned char>	bytes;
		icarusView_t			view;
		if ( !assets.Read( file, bytes, icarusView_t::MAX_BYTES ) ||
			 !view.Open( bytes.Ptr( ), bytes.Num( ), limits, outputNamespace.academy ) ) {
			++malformed;
			report->Printf( "invalid\t%s\t%d\t0\t\t%d\n", file.name, view.ErrorOffset( ), int( view.Error( ) ) );
			continue;
		}
		int					offset = icarusView_t::FIRST_INSTRUCTION;
		icarusInstruction_t op;
		while ( view.ReadInstruction( offset, op ) ) {
			const char *dependency = view.LiteralDependency( op );
			idStr		operands;
			for ( int i = 0; i < op.memberCount; ++i ) {
				icarusMember_t member;
				if ( view.ReadMember( op, i, member ) && member.Text( ) ) {
					if ( operands.Length( ) ) {
						operands += " | ";
					}
					operands += member.Text( );
				}
			}
			idStr row = dependency ? dependency : "";
			row += "\t";
			operands.Replace( "\t", " " );
			row += operands;
			row.Replace( "\r", " " );
			row.Replace( "\n", " " );
			report->Printf( "op\t%s\t%d\t%u\t%s\n", file.name, offset, op.opcode, row.c_str( ) );
			offset = op.nextOffset;
			++instructions;
		}
		icarusTranslation_t		   result;
		char					   failure[ 512 ] = { };
		uint64_t				   work			  = limits.maximumReferences;
		campaignRunContext_t	   context		  = { assets, work };
		idList<icarusSoundEntry_t> sounds;
		campaignSoundContext_t	   audio = { assets, "audit", sounds };
		idList<icarusRoffRequest_t> motions;
		const bool					ok =
			WriteIcarusScriptWithRuns( view, file.name, "audit", NULL, result, failure, work, LoadCampaignIcarusRun,
									   &context, CollectCampaignScriptSound, &audio, false, false, false, &motions );
		// Keep the foreground failure. Only an authored spawn callback
		// may use this second disposition, never an arbitrary RUN dependency.
		if ( !ok && view.AcademySource( ) && result.opcode == ravenIcarus::ID_LOOP ) {
			icarusTranslation_t spawnResult;
			char				spawnFailure[ 512 ];
			sounds.Clear( );
			motions.Clear( );
			if ( WriteIcarusScriptWithRuns( view, file.name, "spawn", NULL, spawnResult, spawnFailure, work,
											LoadCampaignIcarusRun, &context, CollectCampaignScriptSound, &audio, true,
											false, false, &motions ) ) {
				report->Printf( "actor-spawn\t%s\t%d\t%u\t\t%d\n", file.name, result.offset, result.opcode,
								view.Count( ) );
			}
		}
		report->Printf( "%s\t%s\t%d\t%u\t%s\t%d\n", ok ? "translated" : "blocked", file.name, result.offset,
						result.opcode, failure, view.Count( ) );
		if ( ok ) {
			++translated;
		}
	}
	if ( !report->Sync( ) ) {
		common->Warning( "ICARUS report write failed" );
		return;
	}
	common->Printf( "ICARUS audit %s programs=%d instructions=%d translated=%d invalid=%d\n", path, files.Num( ),
					instructions, translated, malformed );
}

static void IcarusTranslate( const char *base, const char *member, const char *stem, bool actorSpawn ) {
	if ( !idGameDirPolicy::IsPortableSegment( stem ) ) {
		common->Warning( "jkxQ3Convert: invalid ICARUS output stem" );
		return;
	}
	assetSet_t			  assets;
	assetReference_t	  reference;
	idList<unsigned char> bytes;
	if ( !OpenSources( base, assets ) || !assets.Find( member, reference ) ||
		 !assets.Read( reference, bytes, icarusView_t::MAX_BYTES ) ) {
		common->Warning( "jkxQ3Convert: cannot read ICARUS archive member '%s'", member );
		return;
	}
	icarusView_t view;
	if ( !view.Open( bytes.Ptr( ), bytes.Num( ), bspSettings_t( ), outputNamespace.academy ) ) {
		common->Warning( "jkxQ3Convert: invalid ICARUS '%s' (error %d at byte %d)", reference.name,
						 int( view.Error( ) ), view.ErrorOffset( ) );
		return;
	}
	const idStr output	= outputNamespace.Assets( "script" ) + stem + ".script";
	const idStr pending = output + ".pending";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: ICARUS output already exists: %s", output.c_str( ) );
		return;
	}
	bool				success;
	icarusTranslation_t result			   = { };
	icarusSoundExport_t sounds			   = { assets, stem, { }, false };
	uint64_t			workBudget		   = bspSettings_t( ).maximumReferences;
	char				failurePath[ 512 ] = { };
	{
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		success = static_cast<idFile *>( file ) != NULL &&
				  WriteIcarusScript( view, stem, file, result, CollectIcarusSound, &sounds, actorSpawn ) &&
				  file->Sync( );
	}
	icarusInstruction_t unresolved;
	const bool			callback = !success && view.AcademySource( ) && result.opcode == ravenIcarus::ID_SET &&
								   view.ReadInstruction( result.offset, unresolved ) &&
								   view.LiteralDependency( unresolved ) != NULL;
	if ( !success && !result.writeFailed &&
		 ( result.opcode == ravenIcarus::ID_RUN || result.opcode == ravenIcarus::ID_PLAY || callback ) ) {
		idList<icarusRoffRequest_t> motions;
		sounds.entries.Clear( );
		sounds.linked					= true;
		campaignRunContext_t runContext = { assets, workBudget };
		idFileLocal			 file( fileSystem->OpenFileWrite( pending ) );
		success = static_cast<idFile *>( file ) != NULL &&
				  WriteIcarusScriptWithRuns( view, reference.name, stem, file, result, failurePath, workBudget,
											 LoadCampaignIcarusRun, &runContext, CollectIcarusSound, &sounds,
											 actorSpawn, false, false, &motions ) &&
				  file->Sync( );
	}
	uint64_t	  outputBudget = 128u * 1024u * 1024u;
	idList<idStr> published;
	for ( int i = 0; i < sounds.entries.Num( ) && success; ++i ) {
		const icarusSoundEntry_t &sound = sounds.entries[ i ];
		success =
			ExportResolvedSound( assets, sound.reference, sound.path, 16u * 1024u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			published.Append( sound.path );
			if ( sound.mode != ICARUS_SOUND_DEFAULT ) {
				idStr shader;
				success = ExportIcarusSoundShader( sound.path, sound.path, shader, outputBudget, false,
												   sound.mode == ICARUS_SOUND_GLOBAL, sound.mode == ICARUS_SOUND_LOOP,
												   sound.mode == ICARUS_SOUND_ARENA );
				if ( success ) {
					published.Append( shader );
				}
			}
		}
	}
	if ( !success || !fileSystem->PromoteFile( pending, output ) ) {
		fileSystem->RemoveFileChecked( pending );
		for ( int i = 0; i < published.Num( ); ++i ) {
			fileSystem->RemoveFileChecked( published[ i ] );
		}
		common->Warning( "jkxQ3Convert: ICARUS translation failed for '%s' (opcode %u at byte %d)",
						 failurePath[ 0 ] != '\0' ? failurePath : reference.name, result.opcode, result.offset );
		return;
	}
	common->Printf( "jkxQ3Convert: translated ICARUS '%s': %d instructions -> %s\n", reference.name,
					result.instructions, output.c_str( ) );
}
