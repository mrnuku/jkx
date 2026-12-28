// Copyright (C) 2026 JKX
// Included by Q3Convert.cpp after the archive and arena readers.
static bool ParseSubmap( entityView_t &view, const bspView_t &bsp, const bspSettings_t &limits, uint64_t held,
						 uint64_t &work ) {
	if ( held >= limits.memoryLimit ) {
		return false;
	}
	entitySettings_t options;
	options.limits = limits;
	options.limits.memoryLimit -= size_t( held );
	options.limits.maximumReferences = work;
	if ( !view.Open( bsp, options ) ) {
		return false;
	}
	work -= view.Diagnostic( ).references;
	return true;
}

static bool ExpandSubmaps( const bspView_t &original, const unsigned char *originalBytes, const char *retailBase,
						   const char *sourceBsp, bspView_t &bsp, idList<unsigned char> &expanded,
						   submap::expansion_t &selection ) {
	entityView_t parent;
	bspSettings_t limits;
	uint64_t	  work = limits.maximumReferences;
	if ( !ParseSubmap( parent, original, limits, 0, work ) ) {
		return false;
	}
	assetSet_t	  assets;
	idStr		  text;
	int			  instance = 0;
	bool		  arena	   = false;
	submap::arenaModes_t	modes	 = { };
	submap::instanceStack_t stack( parent.Count( ) );
	for ( int i = stack.Next( ); i >= 0; i = stack.Next( ) ) {
		// Only the enclosing BSP may supply the team's flag override.
		if ( parent.Find( i, "jkx_submap_team" ) ) {
			common->Warning( "jkxQ3Convert: reserved submap field on entity %d", i );
			return false;
		}
		const entityString_t *type = parent.LastField( i, "classname" );
		if ( !type || !parent.Equal( *type, "misc_bsp" ) ) {
			continue;
		}
		if ( !assets.Count( ) ) {
			// Bind trails and navigation to the archive's original checksum.
			arena_t		  metadata;
			idFile_Memory waypoints;
			if ( !sourceBsp || !OpenSources( retailBase, assets, limits ) ||
				 !ReadMultiplayerArena( assets, original, originalBytes, sourceBsp, metadata, waypoints ) ) {
				return false;
			}
			arena					   = metadata.Playable( );
			modes					   = { metadata.deathmatch, metadata.duel,	   metadata.team,	   metadata.ctf,
										   metadata.siege,		metadata.holocron, metadata.jediMaster };
			const entityRecord_t &last = *parent.Entity( parent.Count( ) - 1 );
			if ( uint64_t( last.offset ) + last.length >= submap::MAX_BYTES ||
				 assets.MemoryBytes( ) + parent.MemoryBytes( ) + original.FileBytes( ) + submap::MAX_BYTES + 1 >
					 limits.memoryLimit ) {
				return false;
			}
			// Reserve once for the token-by-token append across all children.
			text.ReAllocate( submap::MAX_BYTES + 1, true );
			text.Append( reinterpret_cast<const char *>( original.LumpData( LUMP_ENTITIES ) ),
						 last.offset + last.length );
			text += "\n";
		}
		const submap::spawnFilter_t filter = selection.Select( parent, i, arena ? &modes : NULL );
		if ( filter == submap::spawnFilter_t::SKIP ) {
			continue;
		}
		if ( filter != submap::spawnFilter_t::KEEP ) {
			common->Warning( "jkxQ3Convert: invalid misc_bsp %d spawn filter", i );
			return false;
		}
		char  model[ 256 ];
		char  team[ 64 ];
		float origin[ 3 ] = { };
		float angles[ 3 ] = { };
		float angle		  = 0;
		bool  found, vectorAngles;
		if ( !parent.CopyAssetPath( i, "bspmodel", model, sizeof( model ) ) || !model[ 0 ] ||
			 !submap::Placement( parent, i, origin, angles, vectorAngles ) ||
			 !parent.Scalar( i, "angle", angle, found ) ||
			 !RunnerText( parent, i, "teamfilter", team, sizeof( team ) ) ) {
			common->Warning( "jkxQ3Convert: malformed misc_bsp entity %d", i );
			return false;
		}
		// SP_misc_bsp discards pitch and roll. A nonzero angle overrides angles.y.
		const float			  yaw  = angle != 0.0f ? angle : angles[ 1 ];
		const idStr			  path = idStr( "maps/" ) + model + ".bsp";
		assetReference_t	  reference;
		idList<unsigned char> bytes;
		bspView_t			  child;
		entityView_t		  entities;
		const uint64_t		  held = assets.MemoryBytes( ) + parent.MemoryBytes( ) + original.FileBytes( ) +
									 expanded.NumAllocated( ) + text.Allocated( );
		if ( !assets.Find( path, reference ) ) {
			common->Warning( "jkxQ3Convert: missing misc_bsp %d child %s", i, path.c_str( ) );
			return false;
		}
		if ( !stack.Enter( reference.archive, reference.entry, parent.Count( ) ) ) {
			common->Warning( "jkxQ3Convert: misc_bsp cycle or model limit at %s", path.c_str( ) );
			return false;
		}
		if ( held >= limits.memoryLimit ) {
			return false;
		}
		bspSettings_t childBudget = limits;
		childBudget.memoryLimit -= size_t( held );
		childBudget.maximumReferences = work;
		if ( !assets.Read( reference, bytes, childBudget.memoryLimit ) ||
			 !child.Open( bytes.Ptr( ), bytes.Num( ), childBudget ) ||
			 !ParseSubmap( entities, child, limits, held, work ) || !entities.Count( ) ||
			 !entities.Find( 0, "classname" ) || !entities.Equal( *entities.Find( 0, "classname" ), "worldspawn" ) ) {
			common->Warning( "jkxQ3Convert: missing or invalid misc_bsp %d child %s", i, path.c_str( ) );
			return false;
		}
		if ( arena && selection.selected == submap::DEFAULT_WORLD ) {
			// Even an unconditional hull can contain mode-specific children.
			for ( int j = 1; j < entities.Count( ); ++j ) {
				if ( selection.Select( entities, j, &modes ) == submap::spawnFilter_t::INVALID ) {
					return false;
				}
			}
		}
		// Appending keeps original map entity numbers stable for campaign bindings.
		// Budget cumulative copies as well as peak storage for repeated instances.
		const uint64_t cost = ( uint64_t( bsp.FileBytes( ) ) + child.FileBytes( ) + 15 ) / 16 +
							  bsp.Diagnostic( ).referencesChecked + child.Diagnostic( ).referencesChecked;
		++instance;
		if ( cost > work ||
			 !AppendSubmapEntities( entities, origin, yaw, arena, instance, team, bsp.RecordCount( LUMP_MODELS ), text,
									child.RecordCount( LUMP_MODELS ), original.RecordCount( LUMP_MODELS ),
									arena ? &modes : NULL, selection.selected ) ) {
			common->Warning( "jkxQ3Convert: invalid or over-budget submap entities in %s at %d", path.c_str( ), i );
			return false;
		}
		work -= cost;
		idList<unsigned char> merged;
		bspSettings_t		  budget = limits;
		// MergeSubmapGeometry charges both BSPs. Later instances also retain the original.
		const uint64_t resident = assets.MemoryBytes( ) + parent.MemoryBytes( ) + entities.MemoryBytes( ) +
								  text.Allocated( ) + ( expanded.Num( ) ? original.FileBytes( ) : 0 );
		if ( resident >= budget.memoryLimit ) {
			return false;
		}
		budget.memoryLimit -= size_t( resident );
		if ( !MergeSubmapGeometry( bsp, child, origin, yaw, text.c_str( ), text.Length( ) + 1, merged, budget ) ||
			 !bsp.Open( merged.Ptr( ), merged.Num( ), budget ) || !bsp.SetSubmapBrushRange( original ) ) {
			common->Warning( "jkxQ3Convert: invalid or over-budget submap geometry in %s at %d", path.c_str( ), i );
			return false;
		}
		expanded.Swap( merged );
		// Rebind borrowed spans before releasing the previous merge buffer.
		// The arena server only retains a single active child parser.
		if ( !arena ) {
			const uint64_t parsing = assets.MemoryBytes( ) + text.Allocated( ) + original.FileBytes( ) +
									 merged.NumAllocated( ) + bytes.NumAllocated( ) + entities.MemoryBytes( );
			if ( !ParseSubmap( parent, bsp, limits, parsing, work ) ) {
				common->Warning( "jkxQ3Convert: invalid or over-budget merged entities at %s", path.c_str( ) );
				return false;
			}
			stack.SetEnd( parent.Count( ) );
		}
		common->Printf( "jkxQ3Convert: misc_bsp %d instance %d %s, %d child entities, %d brushes, %d surfaces\n", i,
						instance, path.c_str( ), entities.Count( ) - 1, child.RecordCount( LUMP_BRUSHES ),
						child.RecordCount( LUMP_SURFACES ) );
	}
	return true;
}
