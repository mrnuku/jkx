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

public:
	// Q3_Set can supply a behavior path at runtime. Keep validated bytecode
	// for that late entry contract, including RUN children with no BSP root.
	// The map linker uses the compiled units above, never this output tree.
	bool Export( assetSet_t &assets, bool packed ) {
		if ( !Compile( assets, scriptRole_t::Run ) ) {
			return false;
		}
		idList<byte> bytes;
		const idStr	 prefix = outputNamespace.Assets( "scripts" );
		for ( int i = 0; i < inventory.Num( ); ++i ) {
			const auto &source = inventory[ i ];
			char		path[ 512 ];
			if ( !CanonicalIcarusPath( source.name, path ) || idStr::Icmp( path, source.name ) ||
				 !assets.Read( source, bytes, icarusView_t::MAX_BYTES ) ) {
				return false;
			}
			const idStr target	= prefix + ( path + 8 );
			const idStr pending = target + ".pending";
			if ( !packed &&
				 ( fileSystem->ReadFile( target, NULL ) >= 0 || fileSystem->ReadFile( pending, NULL ) >= 0 ) ) {
				common->Warning( "ICARUS output already exists: %s", target.c_str( ) );
				return false;
			}
			bool written;
			{
				idFileLocal file( fileSystem->OpenFileWrite( pending ) );
				written = static_cast<idFile *>( file ) && file->Write( bytes.Ptr( ), bytes.Num( ) ) == bytes.Num( );
			}
			if ( !written || !fileSystem->PromoteFile( pending, target ) ) {
				fileSystem->RemoveFileChecked( pending );
				return false;
			}
		}
		common->Printf( "ICARUS exported %d late callback sources under %s\n", inventory.Num( ), prefix.c_str( ) );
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
