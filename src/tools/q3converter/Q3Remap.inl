// Copyright (C) 2026 JKX
// Called after the scene shader pass so old names can identify every emitted
// declaration, including differing vertex and brush material bindings.
static bool ExportArenaRemaps( const bspView_t &bsp, const char *stem, assetSet_t &assets,
							   const shaderLibrary_t &library, const idList<idStr> &names, idList<mapRemap_t> &remaps,
							   uint64_t held, uint64_t &work, uint64_t &output, uint64_t &imageWork,
							   idList<idStr> &owned, int &generated ) {
	entitySettings_t limits;
	limits.limits.maximumReferences = work;
	const uint64_t used				= held + assets.MemoryBytes( ) + PathMemory( owned );
	if ( used >= limits.limits.memoryLimit ) {
		return false;
	}
	limits.limits.memoryLimit -= size_t( used );
	entityView_t entities;
	if ( !entities.Open( bsp, limits ) ) {
		return false;
	}
	work -= entities.Diagnostic( ).references;
	held += entities.MemoryBytes( );
	idDict replacements;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		if ( !HasShaderRemap( entities, i ) ) {
			continue;
		}
		char oldName[ 64 ];
		char newName[ 64 ];
		char source[ 512 ];
		char target[ 512 ];
		if ( !entities.CopyAssetPath( i, "targetShaderName", oldName, sizeof( oldName ) ) ||
			 !entities.CopyAssetPath( i, "targetShaderNewName", newName, sizeof( newName ) ) ||
			 !archiveView_t::Normalize( oldName, source ) || !archiveView_t::Normalize( newName, target ) ||
			 !RemapWord( oldName ) || !RemapWord( newName ) ) {
			common->Warning( "jkxQ3Convert: invalid shader remap on entity %d", i );
			return false;
		}
		const uint64_t other = held + PathMemory( owned ) + replacements.Allocated( ) +
							   uint64_t( remaps.Num( ) + 16 ) * sizeof( mapRemap_t );
		if ( other + assets.MemoryBytes( ) >= bspSettings_t( ).memoryLimit ) {
			return false;
		}
		const libraryDefinition_t *targetDef   = library.Definition( library.FindModelShader( target ) );
		const libraryDefinition_t *sourceDef   = library.Definition( library.FindModelShader( source ) );
		const char				  *oldKey	   = sourceDef ? sourceDef->name : source;
		const char				  *newKey	   = targetDef ? targetDef->name : target;
		idStr					   destination = replacements.GetString( newKey );
		if ( destination.IsEmpty( ) ) {
			for ( int j = 0; j < names.Num( ); ++j ) {
				bspShader_t shader;
				if ( !work || !bsp.ReadShader( j, shader ) ) {
					return false;
				}
				--work;
				if ( !names[ j ].IsEmpty( ) && SameRemapShader( shader.name, newKey ) ) {
					destination = names[ j ];
					break;
				}
			}
			if ( destination.IsEmpty( ) ) {
				// A replacement used only by G_UseTargets has no BSP shader row.
				const libraryFile_t *file = targetDef ? library.File( targetDef->file ) : NULL;
				const uint64_t		 selected =
					file ? file->view.MemoryBytes( ) + uint64_t( file->bytes.NumAllocated( ) ) : 0;
				shaderView_t		  implicit;
				idList<unsigned char> bytes;
				const idStr			  materialStem = idStr( stem ) + va( "_remap_%d", i );
				if ( !ExportMaterial( assets, file ? file->view : implicit, file ? file->bytes : bytes,
									  targetDef ? targetDef->shader : -1, other - selected, materialStem, destination,
									  owned, work, output, imageWork, targetDef ? NULL : target ) ) {
					common->Warning( "jkxQ3Convert: missing remap destination '%s' for entity %d", newName, i );
					return false;
				}
				++generated;
			}
			replacements.Set( newKey, destination );
		}
		mapRemap_t row = { };
		if ( !BeginRemap( row, i, oldName, newName, destination ) ) {
			return false;
		}
		for ( int j = 0; j < names.Num( ); ++j ) {
			bspShader_t shader;
			if ( !work || !bsp.ReadShader( j, shader ) ) {
				return false;
			}
			--work;
			if ( !names[ j ].IsEmpty( ) && SameRemapShader( shader.name, oldKey ) ) {
				if ( !AddRemapAlias( row, names[ j ] ) ) {
					common->Warning( "jkxQ3Convert: shader aliases exceed worldspawn key limit for entity %d", i );
					return false;
				}
			}
		}
		remaps.Append( row );
	}
	return true;
}

// The same model can be materialized as an LWO, an animated MD3 or a native
// skeletal mesh. Record the actual bound declaration even on cache hits.
static bool RecordModelRemaps( const char *shader, const char *native, uint64_t &work ) {
	idList<mapRemap_t> *rows = outputNamespace.modelRemaps;
	if ( !rows ) {
		return true;
	}
	if ( uint64_t( rows->Num( ) ) > work ) {
		return false;
	}
	work -= uint64_t( rows->Num( ) );
	for ( int i = 0; i < rows->Num( ); ++i ) {
		mapRemap_t &row = ( *rows )[ i ];
		if ( !BindModelRemap( row, shader, native ) ) {
			common->Warning( "jkxQ3Convert: material remap '%s' for entity %d exceeds alias limits at '%s'", row.source,
							 row.sourceEntity, native );
			return false;
		}
	}
	return true;
}

static void FinishArenaRemaps( idList<mapRemap_t> &remaps ) {
	int kept = 0;
	for ( int i = 0; i < remaps.Num( ); ++i ) {
		const mapRemap_t &row = remaps[ i ];
		if ( !row.bound ) {
			common->Warning( "jkxQ3Convert: remap source '%s' on entity %d has no bound BSP or scene model material",
							 row.source, row.sourceEntity );
			continue;
		}
		if ( kept != i ) {
			remaps[ kept ] = row;
		}
		++kept;
	}
	remaps.SetNum( kept );
}
