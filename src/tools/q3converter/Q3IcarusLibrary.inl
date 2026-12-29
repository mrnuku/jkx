// Copyright (C) 2026 JKX
// ICARUS_RegisterScript shares a program, never its execution state. Each
// role uses a distinct entry contract. Compile the whole winning archive
// set for that contract before resolving any scene-local names.
enum class scriptRole_t {
	Run,
	Spawn,
	Prop,
	Arena,
	Count
};

class icarusLibrary_t {
	struct cue_t {
		idStr			  sample;
		int				  offset;
		icarusSoundMode_t mode;
		bool			  missing;
	};

	struct unit_t {
		idStr						body, failure;
		icarusTranslation_t			result;
		idStrList					imports;
		idList<cue_t>				cues;
		idList<icarusRoffRequest_t> motions;
		idDict						exports;
		icarusBehaviorSources_t		sources;
		bool						valid = false;
	};

	struct compiler_t {
		campaignRunContext_t context;
		unit_t				&unit;
	};

	struct bank_t {
		idList<unit_t *> entries;

		~bank_t( ) {
			entries.DeleteContents( true );
		}
	};

	idAutoPtr<bank_t>			 banks[ int( scriptRole_t::Count ) ];
	idList<assetReference_t>	 inventory;
	idHashIndex					 index;
	size_t						 retained = 0;
	static constexpr const char *symbol	  = "__jkxRoot__";

	// Never reinterpret a user-authored string as a linker symbol.
	static bool Reserved( const idList<byte> &bytes ) {
		for ( int i = 0; i + 5 <= bytes.Num( ); ++i ) {
			if ( bytes[ i ] == '_' && !memcmp( bytes.Ptr( ) + i, "__jkx", 5 ) ) {
				return true;
			}
		}
		return false;
	}

	static bool Import( const char *path, idList<byte> &bytes, int limit, void *opaque ) {
		compiler_t &compiler = *static_cast<compiler_t *>( opaque );
		if ( !LoadCampaignIcarusRun( path, bytes, limit, &compiler.context ) ) {
			return false;
		}
		if ( !idStr::CheckExtension( path, ".rof" ) ) {
			if ( Reserved( bytes ) ) {
				return false;
			}
			compiler.unit.imports.AddUnique( path );
		}
		return true;
	}

	static bool Cue( const char *sample, int offset, icarusSoundMode_t mode, char ( &path )[ 128 ], void *opaque ) {
		compiler_t		&compiler = *static_cast<compiler_t *>( opaque );
		auto			&cues	  = compiler.unit.cues;
		assetReference_t ref;
		if ( cues.Num( ) >= 4096 ) {
			return false;
		}
		const bool missing = !ResolveIcarusSound( compiler.context.assets, sample, ref );
		if ( missing ) {
			if ( !MissingIcarusSample( sample, offset, mode, path, false ) ) {
				return false;
			}
		} else {
			idStr::snPrintf( path, sizeof( path ), "__jkxCue%d__", cues.Num( ) );
		}
		cues.Append( cue_t{ sample, offset, mode, missing } );
		return true;
	}

	static size_t Size( const unit_t &unit ) {
		size_t bytes = sizeof( unit ) + unit.body.Allocated( ) + unit.failure.Allocated( ) + unit.exports.Allocated( ) +
					   unit.cues.Allocated( ) + unit.imports.Allocated( ) + unit.motions.Allocated( );
		for ( int i = 0; i < unit.cues.Num( ); ++i ) {
			const auto &cue = unit.cues[ i ];
			bytes += cue.sample.Allocated( );
		}
		for ( int i = 0; i < unit.imports.Num( ); ++i ) {
			const auto &path = unit.imports[ i ];
			bytes += path.Allocated( );
		}
		const auto &s = unit.sources;
		bytes +=
			s.getters.Allocated( ) + s.loopGetters.Allocated( ) + s.values.Allocated( ) + s.destinations.Allocated( );
		for ( int i = 0; i < s.getters.Num( ); ++i ) {
			const auto &name = s.getters[ i ];
			bytes += name.Allocated( );
		}
		for ( int i = 0; i < s.loopGetters.Num( ); ++i ) {
			const auto &name = s.loopGetters[ i ];
			bytes += name.Allocated( );
		}
		for ( int i = 0; i < s.values.Num( ); ++i ) {
			const auto &v = s.values[ i ];
			bytes += v.name.Allocated( ) + v.value.Allocated( );
		}
		for ( int i = 0; i < s.destinations.Num( ); ++i ) {
			const auto &d = s.destinations[ i ];
			bytes += d.assignment.name.Allocated( ) + d.assignment.value.Allocated( );
		}
		return bytes;
	}

	bool Compile( assetSet_t &assets, scriptRole_t role ) {
		auto &bank = banks[ int( role ) ];
		if ( bank )
			return true;
		const bspSettings_t &limits = ConversionContext( ).limits;
		if ( !inventory.Num( ) ) {
			if ( !assets.List( "scripts", ".ibi", inventory, limits, true ) || !inventory.Num( ) )
				return false;
			retained = inventory.Allocated( );
			for ( int i = 0; i < inventory.Num( ); ++i ) {
				index.Add( index.GenerateKey( inventory[ i ].name, false ), i );
			}
		}
		idAutoPtr<bank_t> next( new bank_t );
		const bool		  arena = role == scriptRole_t::Arena;
		size_t			  size	= retained;
		int				  valid = 0;
		scriptRegistry_t  programs;
		idList<byte>	  bytes;
		for ( int f = 0; f < inventory.Num( ); ++f ) {
			const auto &source = inventory[ f ];
			if ( size + assets.MemoryBytes( ) + RUNNER_SCRATCH_BYTES > limits.memoryLimit )
				return false;
			icarusView_t script;
			if ( !assets.Read( source, bytes, icarusView_t::MAX_BYTES ) ||
				 !script.Open( bytes.Ptr( ), bytes.Num( ), limits, outputNamespace.academy ) || Reserved( bytes ) ) {
				common->Warning( "ICARUS invalid input or reserved linker symbol in %s", source.name );
				return false;
			}
			auto &unit = *new unit_t;
			next->entries.Append( &unit );
			uint64_t	  work			 = limits.maximumReferences;
			compiler_t	  compiler		 = { { assets, work, NULL, arena, NULL, &programs }, unit };
			char		  failure[ 512 ] = { };
			idFile_Memory output;
			unit.valid = WriteIcarusScriptWithRuns( script, source.name, symbol, &output, unit.result, failure, work,
													Import, &compiler, Cue, &compiler, role == scriptRole_t::Spawn,
													role == scriptRole_t::Prop, arena, arena ? NULL : &unit.motions,
													&unit.exports, &unit.sources, true );
			if ( unit.valid ) {
				if ( output.Length( ) > RUNNER_SCRIPT_LIMIT )
					return false;
				if ( output.Length( ) )
					unit.body.Append( output.GetDataPtr( ), output.Length( ) );
				++valid;
			} else {
				unit.failure = failure;
			}
			size += Size( unit );
		}
		if ( size + assets.MemoryBytes( ) + RUNNER_SCRATCH_BYTES > limits.memoryLimit )
			return false;
		retained = size;
		bank.reset( next.release( ) );
		common->Printf( "ICARUS %s PK3 role %d: %d/%d programs ready, %llu bytes retained\n", outputNamespace.assets,
						int( role ), valid, inventory.Num( ), static_cast<unsigned long long>( retained ) );
		return true;
	}

	struct libraryMedia_t {
		idDict	  samples;
		idDict	  shaders;
		idStrList owned;
		idStr	  declarations;
	};

	// Scene cues use numbered declarations. A reusable callback can run
	// outside its original scene, so bind the retail sample and channel.
	static bool RenderCallback( assetSet_t &assets, const unit_t &unit, const char *stem, libraryMedia_t &media,
								idStr &text ) {
		idStr body = unit.body;
		body.Replace( symbol, stem );
		for ( int i = 0; i < unit.cues.Num( ); ++i ) {
			const cue_t &cue = unit.cues[ i ];
			if ( cue.missing ) {
				continue;
			}
			assetReference_t sample;
			if ( !ResolveIcarusSound( assets, cue.sample, sample ) ) {
				return false;
			}
			idStr			  wave	= RetailWavePath( sample.name );
			const idKeyValue *prior = media.samples.FindKey( wave );
			if ( prior ) {
				if ( prior->GetValue( ).Icmp( sample.name ) ) {
					common->Warning( "ICARUS sample collision at %s", wave.c_str( ) );
					return false;
				}
			} else {
				if ( !BindRetailSound( assets, sample, wave, media.owned, 16u * 1024u * 1024u, NULL, NULL ) ) {
					return false;
				}
				media.samples.Set( wave, sample.name );
			}
			const idStr		  shader   = va( "sound/%s/icarus_%08x_%d", outputNamespace.assets,
											 CRC32_BlockChecksum( wave.c_str( ), wave.Length( ) ), int( cue.mode ) );
			const idKeyValue *existing = media.shaders.FindKey( shader );
			if ( existing ) {
				if ( existing->GetValue( ) != wave ) {
					common->Warning( "ICARUS shader collision at %s", shader.c_str( ) );
					return false;
				}
			} else {
				media.shaders.Set( shader, wave );
				media.declarations += IcarusSoundDeclaration(
					shader, wave, false, cue.mode == ICARUS_SOUND_GLOBAL, cue.mode == ICARUS_SOUND_LOOP,
					cue.mode == ICARUS_SOUND_ARENA || cue.mode == ICARUS_SOUND_DEFAULT );
			}
			body.Replace( va( "__jkxCue%d__", i ), shader );
		}
		if ( body.Find( "__jkx" ) >= 0 || body.Length( ) > RUNNER_SCRIPT_LIMIT ) {
			return false;
		}
		text += body;
		return true;
	}

public:
	// Q3_Set can supply a behavior path at runtime. Emit a complete Q4 unit
	// for each independent entry. RUN children sharing a task scope are
	// already folded into the owner's body by EmitIcarusRun.
	bool Export( assetSet_t &assets, bool packed ) {
		const bool academy = outputNamespace.academy;
		if ( !Compile( assets, scriptRole_t::Run ) || !Compile( assets, scriptRole_t::Spawn ) ||
			 ( academy && !Compile( assets, scriptRole_t::Arena ) ) ) {
			return false;
		}
		idFile_Memory		declarations;
		icarusTranslation_t result = { };
		if ( !WriteIcarusDeclarations( &declarations, result ) ) {
			return false;
		}
		const idStr prefix = outputNamespace.Assets( "scripts" );
		const idStr header = prefix + "icarus.inc";
		if ( ( !packed && ( fileSystem->ReadFile( header, NULL ) >= 0 ||
							fileSystem->ReadFile( header + ".pending", NULL ) >= 0 ) ) ||
			 !PublishGeneratedFile( header, declarations.GetDataPtr( ), declarations.Length( ) ) ) {
			return false;
		}
		const idStr	   sounds = va( "sound/%s_icarus.sndshd", outputNamespace.assets );
		libraryMedia_t media;
		idDict		   names;
		int			   exported = 0;
		int			   spawned	= 0;
		int			   arenas	= 0;
		for ( int i = 0; i < inventory.Num( ); ++i ) {
			const assetReference_t &source = inventory[ i ];
			char					path[ 512 ];
			if ( !CanonicalIcarusPath( source.name, path ) || idStr::Icmp( path, source.name ) ) {
				return false;
			}
			const unit_t &run	= *banks[ int( scriptRole_t::Run ) ]->entries[ i ];
			const unit_t &spawn = *banks[ int( scriptRole_t::Spawn ) ]->entries[ i ];
			const unit_t *arena = academy ? banks[ int( scriptRole_t::Arena ) ]->entries[ i ] : NULL;
			const bool	  actor = !run.valid && spawn.valid && run.result.opcode == ravenIcarus::ID_LOOP;
			const bool	  mp	= arena && arena->valid;
			if ( !run.valid && !actor && !mp ) {
				common->Warning( "ICARUS no independent entry for %s (opcode %u at %d in %s)", path, run.result.opcode,
								 run.result.offset, run.failure.c_str( ) );
				return false;
			}
			idStr target = prefix + ( path + 8 );
			target.SetFileExtension( "script" );
			target.ToLower( );
			const idStr stem = va( "pk3_%08x", CRC32_BlockChecksum( target.c_str( ), target.Length( ) ) );
			if ( names.FindKey( stem ) || ( !packed && ( fileSystem->ReadFile( target, NULL ) >= 0 ||
														 fileSystem->ReadFile( target + ".pending", NULL ) >= 0 ) ) ) {
				common->Warning( "ICARUS duplicate script or entry name at %s", target.c_str( ) );
				return false;
			}
			names.Set( stem, target );
			idStr text;
			if ( academy ) {
				text += "#ifdef JKX_ICARUS_ARENA\n";
				if ( mp ) {
					if ( !RenderCallback( assets, *arena, stem, media, text ) ) {
						return false;
					}
					++arenas;
				}
				text += "#else\n";
			}
			if ( run.valid || actor ) {
				// Infinite patrols require the spawn lifetime. A dynamic USE
				// assignment must never enter one as a foreground runner.
				const idStr entry = actor ? "spawn_" + stem : stem;
				if ( !RenderCallback( assets, actor ? spawn : run, entry, media, text ) ) {
					return false;
				}
				if ( actor ) {
					++spawned;
				}
			}
			if ( academy ) {
				text += "#endif\n";
			}
			if ( !PublishGeneratedFile( target, text.c_str( ), text.Length( ) ) ) {
				return false;
			}
			++exported;
		}
		if ( media.declarations.Length( ) &&
			 ( ( !packed && ( fileSystem->ReadFile( sounds, NULL ) >= 0 ||
							  fileSystem->ReadFile( sounds + ".pending", NULL ) >= 0 ) ) ||
			   !PublishGeneratedFile( sounds, media.declarations.c_str( ), media.declarations.Length( ) ) ) ) {
			return false;
		}
		common->Printf( "ICARUS exported %d/%d Q4 scripts under %s (%d actor, %d arena, %d samples)\n", exported,
						inventory.Num( ), prefix.c_str( ), spawned, arenas, media.samples.GetNumKeyVals( ) );
		return true;
	}

	bool Bind( const char *path, const char *stem, scriptRole_t role, campaignRunContext_t &context,
			   campaignRunners_t &campaign, campaignSoundContext_t &audio, idFile &file, icarusTranslation_t &result,
			   char ( &failure )[ 512 ], bool standalone ) {
		result = { };
		idStr::Copynz( failure, path, sizeof( failure ) );
		assetReference_t source;
		if ( !context.assets.Find( path, source ) || !Compile( context.assets, role ) )
			return false;
		int i = index.First( index.GenerateKey( source.name, false ) );
		for ( ; i >= 0; i = index.Next( i ) ) {
			if ( inventory[ i ].archive == source.archive && inventory[ i ].entry == source.entry )
				break;
		}
		if ( i < 0 )
			return false;
		const unit_t &unit = *banks[ int( role ) ]->entries[ i ];
		result			   = unit.result;
		if ( !unit.valid ) {
			if ( unit.failure.Length( ) )
				idStr::Copynz( failure, unit.failure, sizeof( failure ) );
			return false;
		}
		// Nested RUNs can add skip receivers and arena ROFFs. The root
		// has already been inspected by the caller when choosing its role.
		if ( context.skips || context.arenaUse ) {
			idList<byte> input;
			for ( int j = 0; j < unit.imports.Num( ); ++j ) {
				if ( !LoadCampaignIcarusRun( unit.imports[ j ], input, icarusView_t::MAX_BYTES, &context ) )
					return false;
			}
		}
		idStr body = unit.body;
		body.Replace( symbol, stem );
		for ( int j = 0; j < unit.cues.Num( ); ++j ) {
			const auto &cue = unit.cues[ j ];
			char		name[ 128 ];
			if ( !CollectCampaignScriptSound( cue.sample, cue.offset, cue.mode, name, &audio ) ||
				 cue.missing != ( name[ 0 ] == '\0' ) )
				return false;
			if ( !cue.missing ) {
				body.Replace( va( "__jkxCue%d__", j ), name );
			}
		}
		for ( int j = 0; j < unit.motions.Num( ); ++j ) {
			icarusRoffRequest_t motion = unit.motions[ j ];
			if ( !motion.receiver[ 0 ] ) {
				// BindActorBehaviors shares a function across actors using the
				// same BSET program. Bind the clip on every such owner.
				idStr::snPrintf( motion.ownerFunction, sizeof( motion.ownerFunction ), "%sicarus_%s",
								 outputNamespace.academy ? "jk3::" : "", stem );
			}
			int			k	   = 0;
			for ( ; k < campaign.motions.Num( ); ++k ) {
				if ( !idStr::Icmp( campaign.motions[ k ].receiver, motion.receiver ) &&
					 !idStr::Icmp( campaign.motions[ k ].ownerFunction, motion.ownerFunction ) &&
					 !idStr::Icmp( campaign.motions[ k ].path, motion.path ) ) {
					break;
				}
			}
			if ( k == campaign.motions.Num( ) ) {
				if ( k >= 64 )
					return false;
				campaign.motions.Append( motion );
			}
		}
		if ( body.Length( ) > RUNNER_SCRIPT_LIMIT ||
			 ( ( standalone || !campaign.declarationsWritten ) && !WriteIcarusDeclarations( &file, result ) ) ||
			 file.Write( body.c_str( ), body.Length( ) ) != body.Length( ) )
			return false;
		if ( !standalone ) {
			auto &sources = campaign.behaviorSources;
			sources.getters.Append( unit.sources.getters );
			sources.loopGetters.Append( unit.sources.loopGetters );
			sources.values.Append( unit.sources.values );
			sources.destinations.Append( unit.sources.destinations );
			for ( int j = 0; j < unit.exports.GetNumKeyVals( ); ++j ) {
				const auto *binding = unit.exports.GetKeyVal( j );
				if ( !campaign.behaviorPrograms.FindKey( binding->GetKey( ) ) ) {
					idStr function = binding->GetValue( );
					function.Replace( symbol, stem );
					campaign.behaviorPrograms.Set( binding->GetKey( ), function );
				}
			}
		}
		failure[ 0 ] = '\0';
		return true;
	}
};

static icarusLibrary_t &CampaignLibrary( const assetSet_t &assets ) {
	auto &context = ConversionContext( );
	auto &library =
		context.recipe && SameCampaignSources( assets, *context.recipe ) ? context.recipe->scripts : context.scripts;
	if ( !library.get( ) )
		library.reset( new icarusLibrary_t );
	return *library;
}
