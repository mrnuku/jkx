// Included by Q3Convert.cpp after the archive and arena readers.
static bool ExpandSubmaps( const bspView_t &original, const unsigned char *originalBytes, const char *retailBase,
						   const char *sourceBsp, bspView_t &bsp, idList<unsigned char> &expanded ) {
	entityView_t parent;
	if ( !parent.Open( original ) ) {
		return false;
	}
	assetSet_t	  assets;
	idStr		  text;
	int			  instance = 0;
	bool		  arena	   = false;
	bspSettings_t limits;
	uint64_t	  work = limits.maximumReferences;
	for ( int i = 0; i < parent.Count( ); ++i ) {
		// Only the enclosing BSP may supply the team's flag override.
		if ( parent.Find( i, "jkx_submap_team" ) ) {
			common->Warning( "jkxQ3Convert: reserved submap field on entity %d", i );
			return false;
		}
		const entityString_t *type = parent.Find( i, "classname" );
		if ( !type || !parent.Equal( *type, "misc_bsp" ) ) {
			continue;
		}
		if ( !instance ) {
			// Bind trails and navigation to the archive's original checksum.
			arena_t		  metadata;
			idFile_Memory waypoints;
			if ( !sourceBsp || !OpenSources( retailBase, assets, limits ) ||
				 !ReadMultiplayerArena( assets, original, originalBytes, sourceBsp, metadata, waypoints ) ) {
				return false;
			}
			arena = metadata.deathmatch || metadata.duel || metadata.team || metadata.ctf || metadata.siege;
			const entityRecord_t &last = *parent.Entity( parent.Count( ) - 1 );
			text.Append( reinterpret_cast<const char *>( original.LumpData( LUMP_ENTITIES ) ),
						 last.offset + last.length );
			text += "\n";
		}
		char  model[ 256 ];
		char  team[ 64 ];
		float origin[ 3 ] = { };
		float angles[ 3 ] = { };
		float angle		  = 0;
		bool  found;
		if ( !parent.CopyAssetPath( i, "bspmodel", model, sizeof( model ) ) || !model[ 0 ] ||
			 !parent.Vector( i, "origin", origin, found ) || !parent.Vector( i, "angles", angles, found ) ||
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
		if ( held >= limits.memoryLimit || !assets.Find( path, reference ) ||
			 !assets.Read( reference, bytes, limits.memoryLimit - held ) ||
			 !child.Open( bytes.Ptr( ), bytes.Num( ), limits ) || !entities.Open( child ) || !entities.Count( ) ||
			 !entities.Find( 0, "classname" ) || !entities.Equal( *entities.Find( 0, "classname" ), "worldspawn" ) ) {
			common->Warning( "jkxQ3Convert: missing or invalid misc_bsp %d child %s", i, path.c_str( ) );
			return false;
		}
		// Appending keeps original map entity numbers stable for campaign bindings.
		// Budget cumulative copies as well as peak storage for repeated instances.
		const uint64_t cost = ( uint64_t( bsp.FileBytes( ) ) + child.FileBytes( ) + 15 ) / 16 +
							  bsp.Diagnostic( ).referencesChecked + child.Diagnostic( ).referencesChecked;
		++instance;
		if ( cost > work ||
			 !AppendSubmapEntities( entities, origin, yaw, arena, instance, team, bsp.RecordCount( LUMP_MODELS ), text,
									child.RecordCount( LUMP_MODELS ) ) ) {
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
		common->Printf( "jkxQ3Convert: misc_bsp %d instance %d %s, %d child entities, %d brushes, %d surfaces\n", i,
						instance, path.c_str( ), entities.Count( ) - 1, child.RecordCount( LUMP_BRUSHES ),
						child.RecordCount( LUMP_SURFACES ) );
	}
	return true;
}
