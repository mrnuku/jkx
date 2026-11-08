// Native engine tool command, independent of campaign state.
#include "Q3Convert.h"
#include "Q3Lwo.h"
#include "Q3Map.h"
#include "Q3Archive.h"
#include "Q3Shader.h"
#include "Q3Material.h"
#include "Q3Assets.h"
#include "Q3ShaderLibrary.h"
#include "../../framework/GameDirPolicy.h"
#include "../../idlib/CryptoHash.h"
#include "../../renderer/Material.h"

namespace q3converter {
static int CompareArchiveNames( const idStr *a, const idStr *b ) {
	const int order = idStr::Icmp( a->c_str( ), b->c_str( ) );
	return order != 0 ? order : idStr::Cmp( a->c_str( ), b->c_str( ) );
}

static bool OpenSources( const char *base, assetSet_t &assets ) {
	idList<idStr> files;
	if ( Sys_ListFiles( base, ".pk3", files ) <= 0 || files.Num( ) > 32 ) {
		common->Warning( "q3Convert: expected 1-32 source PK3 archives in %s", base );
		return false;
	}
	files.Sort( CompareArchiveNames );
	for ( int i = 0; i < files.Num( ); ++i ) {
		if ( i != 0 && idStr::Icmp( files[ i ], files[ i - 1 ] ) == 0 ) {
			common->Warning( "q3Convert: case-colliding source archive names" );
			return false;
		}
		const idStr path = idStr( base ) + "/" + files[ i ];
		idFileLocal file( fileSystem->OpenExplicitFileRead( path ) );
		if ( static_cast<idFile *>( file ) == NULL || !assets.Add( path, file->Length( ) ) ) {
			common->Warning( "q3Convert: source archive failed: %s (error %d)", path.c_str( ),
							 int( assets.Diagnostic( ).error ) );
			return false;
		}
	}
	return true;
}

static void ConvertMaterial( const idCmdArgs &args ) {
	if ( !idGameDirPolicy::IsPortableSegment( args.Argv( 5 ) ) ) {
		common->Warning( "q3Convert: material output stem must be one portable filename segment" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( args.Argv( 2 ), assets ) ) {
		return;
	}
	assetReference_t	  shaderReference;
	idList<unsigned char>		 explicitBytes;
	shaderView_t				 explicitSource;
	shaderLibrary_t				 library;
	const shaderView_t			*selectedSource = &explicitSource;
	const idList<unsigned char> *selectedBytes	= &explicitBytes;
	int							 shader			= -1;
	uint64_t					 libraryExtra	= 0;
	if ( strcmp( args.Argv( 3 ), "-" ) == 0 ) {
		if ( !library.Open( assets ) ) {
			common->Warning( "q3Convert: shader library failed (%d, source %s, line %d)",
							 int( library.Diagnostic( ).error ), library.Diagnostic( ).source.name,
							 library.Diagnostic( ).shader.line );
			return;
		}
		const libraryDefinition_t *definition = library.Definition( library.Find( args.Argv( 4 ) ) );
		if ( definition == NULL ) {
			common->Warning( "q3Convert: shader definition not found in effective library" );
			return;
		}
		const libraryFile_t *file = library.File( definition->file );
		selectedSource			  = &file->view;
		selectedBytes			  = &file->bytes;
		shader					  = definition->shader;
		libraryExtra = library.MemoryBytes( ) - file->view.MemoryBytes( ) - uint64_t( file->bytes.NumAllocated( ) );
		common->Printf( "q3Convert: library selected %s definition %d (%d duplicate records in library)\n",
						file->source.name, shader, library.DuplicateCount( ) );
	} else {
		if ( !assets.Find( args.Argv( 3 ), shaderReference ) ||
			 !assets.Read( shaderReference, explicitBytes, 16u * 1024u * 1024u ) ) {
			common->Warning( "q3Convert: shader source member is missing or unreadable" );
			return;
		}
		shaderSettings_t shaderSettings;
		shaderSettings.limits.memoryLimit -= size_t( assets.MemoryBytes( ) );
		if ( !explicitSource.Open( explicitBytes.Ptr( ), explicitBytes.Num( ), shaderSettings ) ) {
			common->Warning( "q3Convert: invalid source shader text (line %d)", explicitSource.Diagnostic( ).line );
			return;
		}
		shader = explicitSource.FindShader( args.Argv( 4 ) );
		if ( shader < 0 || explicitSource.FindShader( args.Argv( 4 ), shader ) >= 0 ) {
			common->Warning( "q3Convert: selected shader is missing or duplicated in the selected source file" );
			return;
		}
	}
	const shaderView_t			&source		 = *selectedSource;
	const idList<unsigned char> &shaderBytes = *selectedBytes;
	materialSettings_t settings;
	const uint64_t	   globalBudget = settings.limits.memoryLimit;
	if ( assets.MemoryBytes( ) + libraryExtra + 262144 >= globalBudget ) {
		common->Warning( "q3Convert: source archive metadata leaves no material working budget" );
		return;
	}
	settings.limits.memoryLimit -= size_t( assets.MemoryBytes( ) + libraryExtra + 262144 );
	materialPlan_t		 plan;
	materialDiagnostic_t diagnostic;
	if ( !PlanMaterial( source, shader, settings, plan, diagnostic ) ) {
		char operation[ 256 ] = { 0 };
		source.CopyToken( diagnostic.token, operation, sizeof( operation ) );
		common->Warning( "q3Convert: material planning failed (%d, line %d, token '%s'); no placeholder generated",
						 int( diagnostic.error ), diagnostic.line, operation );
		return;
	}
	const idStr				 prefix		= idStr( "textures/q3convert/" ) + args.Argv( 5 ) + "/";
	const idStr				 nativeName = prefix + "material";
	idList<assetReference_t> images;
	idList<idStr>			 paths;
	idList<int>				 imageForStage;
	imageForStage.SetNum( plan.stages.Num( ) );
	for ( int i = 0; i < plan.stages.Num( ); ++i ) {
		assetReference_t image;
		if ( !assets.Image( plan.stages[ i ].image, image ) ) {
			common->Warning( "q3Convert: missing image dependency %s", plan.stages[ i ].image );
			return;
		}
		int selected = -1;
		for ( int j = 0; j < images.Num( ); ++j ) {
			if ( strcmp( images[ j ].name, image.name ) == 0 ) {
				selected = j;
				break;
			}
		}
		if ( selected < 0 ) {
			selected = images.Append( image );
			if ( image.builtin ) {
				paths.Append( "_white" );
			} else {
				idStr output = prefix;
				output += va( "image_%d", selected );
				output += image.name + strlen( image.name ) - 4;
				paths.Append( output );
			}
		}
		imageForStage[ i ] = selected;
	}
	const idStr	  materialPath = idStr( "materials/q3convert/" ) + args.Argv( 5 ) + ".mtr";
	idList<idStr> outputs;
	for ( int i = 0; i < images.Num( ); ++i ) {
		if ( !images[ i ].builtin ) {
			outputs.Append( paths[ i ] );
		}
	}
	const idStr sourcePath = idStr( "source/q3convert/" ) + args.Argv( 5 ) + ".shader";
	outputs.Append( sourcePath );
	outputs.Append( materialPath );
	for ( int i = 0; i < outputs.Num( ); ++i ) {
		const idStr pending = outputs[ i ] + ".pending";
		if ( fileSystem->ReadFile( outputs[ i ], NULL ) >= 0 || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
			common->Warning( "q3Convert: material output set already exists: %s", outputs[ i ].c_str( ) );
			return;
		}
	}
	// Account for all held parser/planner state before reading a dependency buffer.
	const uint64_t held = assets.MemoryBytes( ) + libraryExtra + source.MemoryBytes( ) +
						  uint64_t( shaderBytes.NumAllocated( ) ) +
						  uint64_t( plan.stages.NumAllocated( ) ) * sizeof( materialStage_t ) + 262144;
	if ( held >= globalBudget ) {
		common->Warning( "q3Convert: material state exceeds the working-memory budget" );
		return;
	}
	const uint64_t imageLimit = globalBudget - held < 64u * 1024u * 1024u ? globalBudget - held : 64u * 1024u * 1024u;
	bool		   success	  = true;
	int			   created	  = 0;
	int			   promoted	  = 0;
	idList<unsigned char> bytes;
	for ( int i = 0; i < images.Num( ) && success; ++i ) {
		if ( images[ i ].builtin ) {
			continue;
		}
		if ( !assets.Read( images[ i ], bytes, imageLimit ) ) {
			success = false;
			break;
		}
		const idStr pending = paths[ i ] + ".pending";
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		if ( static_cast<idFile *>( file ) == NULL ) {
			success = false;
			break;
		}
		++created;
		success = file->Write( bytes.Ptr( ), bytes.Num( ) ) == bytes.Num( ) && file->Sync( );
	}
	bytes.Clear( );
	if ( success ) {
		const idStr pending = sourcePath + ".pending";
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		if ( static_cast<idFile *>( file ) == NULL ) {
			success = false;
		} else {
			++created;
			const shaderRecord_t *record = source.Shader( shader );
			success =
				file->Write( shaderBytes.Ptr( ) + record->offset, record->length ) == record->length && file->Sync( );
		}
	}
	if ( success ) {
		const idStr pending = materialPath + ".pending";
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		if ( static_cast<idFile *>( file ) == NULL ) {
			success = false;
		} else {
			++created;
			idList<const char *> resolved;
			resolved.SetNum( plan.stages.Num( ) );
			for ( int i = 0; i < plan.stages.Num( ); ++i ) {
				resolved[ i ] = paths[ imageForStage[ i ] ].c_str( );
			}
			success = WriteMaterial( source, plan, nativeName, resolved.Ptr( ), *static_cast<idFile *>( file ),
									 settings, diagnostic ) &&
					  file->Sync( );
		}
	}
	for ( int i = 0; i < outputs.Num( ) && success; ++i ) {
		success = fileSystem->PromoteFile( outputs[ i ] + ".pending", outputs[ i ] );
		if ( success ) {
			++promoted;
		}
	}
	if ( !success ) {
		for ( int i = 0; i < created; ++i ) {
			fileSystem->RemoveFileChecked( outputs[ i ] + ".pending" );
		}
		for ( int i = 0; i < promoted; ++i ) {
			fileSystem->RemoveFileChecked( outputs[ i ] );
		}
		common->Warning( "q3Convert: material output failed; incomplete owned outputs removed" );
		return;
	}
	declManager->RegisterDeclFolder( "materials/q3convert", ".mtr", DECL_MATERIAL );
	const idMaterial  *native			= declManager->FindMaterial( nativeName, false );
	materialCoverage_t expectedCoverage = plan.translucent ? MC_TRANSLUCENT : MC_OPAQUE;
	for ( int i = 0; i < plan.stages.Num( ); ++i ) {
		if ( plan.stages[ i ].alphaTest != MATERIAL_ALPHA_NONE ) {
			expectedCoverage = MC_PERFORATED;
		}
	}
	if ( native == NULL || native->TestMaterialFlag( MF_DEFAULTED ) || native->Coverage( ) != expectedCoverage ||
		 idStr::Icmp( native->GetFileName( ), materialPath ) != 0 ) {
		for ( int i = 0; i < outputs.Num( ); ++i ) {
			fileSystem->RemoveFileChecked( outputs[ i ] );
		}
		common->Warning( "q3Convert: native material parse/coverage check failed; owned output set removed" );
		return;
	}
	common->Printf( "q3Convert: native material parse verified (coverage %d, %d native stages)\n",
					int( native->Coverage( ) ), native->GetNumStages( ) );
	common->Printf(
		"q3Convert: generated native material %s (%d stages, %d unique image references, %d removed lightmap stages, "
		"%d retained lighting records, %d approximations)\n",
		nativeName.c_str( ), plan.stages.Num( ), images.Num( ), plan.excludedLightmapStages, plan.retainedLightingLines,
		plan.approximations );
}

static void ShaderInfo( const idCmdArgs &args ) {
	idFileLocal file( fileSystem->OpenExplicitFileRead( args.Argv( 2 ) ) );
	if ( static_cast<idFile *>( file ) == NULL ) {
		common->Warning( "q3Convert: cannot open shader source '%s'", args.Argv( 2 ) );
		return;
	}
	shaderSettings_t settings;
	const int		 length = file->Length( );
	if ( length < 0 || length > settings.maximumInputBytes ) {
		common->Warning( "q3Convert: shader input exceeds its file budget" );
		return;
	}
	idList<unsigned char> bytes;
	bytes.SetNum( length );
	if ( file->Read( bytes.Ptr( ), length ) != length ) {
		common->Warning( "q3Convert: incomplete shader source read" );
		return;
	}
	shaderView_t source;
	if ( !source.Open( bytes.Ptr( ), bytes.Num( ), settings ) ) {
		common->Warning( "q3Convert: shader decode failed (%d, byte %d, line %d)", int( source.Diagnostic( ).error ),
						 source.Diagnostic( ).offset, source.Diagnostic( ).line );
		return;
	}
	int surfaceLights = 0;
	int suns		  = 0;
	int otherLighting = 0;
	for ( int i = 0; i < source.DirectiveCount( ); ++i ) {
		const shaderLightingKind_t kind = source.LightingKind( i );
		if ( kind == SHADER_LIGHT_SURFACE ) {
			++surfaceLights;
		} else if ( kind == SHADER_LIGHT_SUN || kind == SHADER_LIGHT_SUN_EXT ) {
			++suns;
		} else if ( kind != SHADER_LIGHT_NONE ) {
			++otherLighting;
		}
	}
	common->Printf( "q3Convert: shader source decoded: %d definitions, %d stages, %d directive lines, %d tokens\n",
					source.Count( ), source.StageCount( ), source.DirectiveCount( ), source.TokenCount( ) );
	common->Printf(
		"q3Convert: retained %d surface-light, %d sun and %d other lighting metadata lines; native materials "
		"and light entities are not generated by shader-info.\n",
		surfaceLights, suns, otherLighting );
}

static void ExtractArchive( const idCmdArgs &args ) {
	const idStr output	= idStr( "source/q3convert/" ) + args.Argv( 4 ) + ".bin";
	const idStr pending = output + ".pending";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
		common->Warning( "q3Convert: archive destination already exists: %s", output.c_str( ) );
		return;
	}
	idFileLocal source( fileSystem->OpenExplicitFileRead( args.Argv( 2 ) ) );
	if ( static_cast<idFile *>( source ) == NULL ) {
		common->Warning( "q3Convert: cannot open source PK3 '%s'", args.Argv( 2 ) );
		return;
	}
	archiveView_t archive;
	if ( !archive.Open( args.Argv( 2 ), source->Length( ) ) ) {
		common->Warning( "q3Convert: PK3 indexing failed (%d, entry %d)", int( archive.Diagnostic( ).error ),
						 archive.Diagnostic( ).ordinal );
		return;
	}
	const int			  selected = archive.Find( args.Argv( 3 ) );
	idList<unsigned char> bytes;
	if ( !archive.Read( selected, bytes ) ) {
		common->Warning( "q3Convert: PK3 member read failed (%d, entry %d)", int( archive.Diagnostic( ).error ),
						 archive.Diagnostic( ).ordinal );
		return;
	}
	bool success = false;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		if ( static_cast<idFile *>( file ) == NULL ) {
			common->Warning( "q3Convert: cannot create pending archive output" );
			return;
		}
		success = file->Write( bytes.Ptr( ), bytes.Num( ) ) == bytes.Num( ) && file->Sync( );
	}
	if ( !success || !fileSystem->PromoteFile( pending, output ) ) {
		fileSystem->RemoveFileChecked( pending );
		common->Warning( "q3Convert: archive member write failed" );
		return;
	}
	unsigned char digest[ 32 ];
	idCrypto::SHA256( bytes.Ptr( ), size_t( bytes.Num( ) ), digest );
	char		hash[ 65 ];
	const char *hex = "0123456789abcdef";
	for ( int i = 0; i < 32; ++i ) {
		hash[ i * 2 ]	  = hex[ digest[ i ] >> 4 ];
		hash[ i * 2 + 1 ] = hex[ digest[ i ] & 15 ];
	}
	hash[ 64 ] = '\0';
	common->Printf( "q3Convert: extracted %s to %s (%d bytes, SHA-256 %s; %d indexed files, %d duplicate overrides)\n",
					archive.Entry( selected )->name, output.c_str( ), bytes.Num( ), hash, archive.Count( ),
					archive.DuplicateCount( ) );
}

static bool ModelIndex( const char *text, int count, int &value ) {
	value = 0;
	if ( text == NULL || text[ 0 ] == '\0' ) {
		return false;
	}
	for ( int i = 0; text[ i ] != '\0'; ++i ) {
		const int digit = text[ i ] - '0';
		if ( digit < 0 || digit > 9 || value > ( 0x7fffffff - digit ) / 10 ) {
			return false;
		}
		value = value * 10 + digit;
	}
	return value < count;
}

static bool IsPlayerStart( const entityView_t &entities, int index ) {
	const entityString_t *classname = entities.Find( index, "classname" );
	return classname != NULL && ( entities.Equal( *classname, "info_player_start" ) ||
								  entities.Equal( *classname, "info_player_deathmatch" ) );
}

static bool PrepareStarts( const bspView_t &bsp, int modelIndex, const entityView_t &entities,
						   idList<mapStart_t> &starts, geometrySettings_t &geometry ) {
	int count = 0;
	if ( modelIndex == 0 ) {
		for ( int i = 0; i < entities.Count( ); ++i ) {
			if ( IsPlayerStart( entities, i ) ) {
				++count;
			}
		}
	}
	const uint64_t held = entities.MemoryBytes( ) + uint64_t( count + 16 ) * sizeof( mapStart_t ) + 4096;
	if ( held + uint64_t( bsp.FileBytes( ) ) + 65536 > geometry.limits.memoryLimit ) {
		common->Warning( "q3Convert: source entity/start metadata exceeds the working-memory budget" );
		return false;
	}
	starts.SetNum( count );
	int next = 0;
	for ( int i = 0; i < entities.Count( ) && next < count; ++i ) {
		if ( !IsPlayerStart( entities, i ) ) {
			continue;
		}
		mapStart_t &start  = starts[ next++ ];
		start			   = mapStart_t( );
		start.sourceEntity = i;
		float angles[ 3 ]  = { 0, 0, 0 };
		bool  found;
		if ( !entities.Vector( i, "origin", start.origin, found ) || !entities.Vector( i, "angles", angles, found ) ||
			 ( !found && !entities.Scalar( i, "angle", angles[ 1 ], found ) ) ) {
			common->Warning( "q3Convert: invalid player-start pose at source entity %d", i );
			return false;
		}
		const idMat3 axis = idAngles( angles[ 0 ], angles[ 1 ], angles[ 2 ] ).ToMat3( );
		memcpy( start.rotation, axis.ToFloatPtr( ), sizeof( start.rotation ) );
	}
	geometry.limits.memoryLimit -= size_t( held );
	geometry.limits.maximumReferences -= entities.Diagnostic( ).references;
	return true;
}

static void ExportMap( const bspView_t &bsp, const unsigned char *sourceBytes, int modelIndex, const char *stem,
					   bool withModel ) {
	entityView_t entities;
	if ( !entities.Open( bsp ) ) {
		common->Warning( "q3Convert: source entity decode failed (%d, entity %d, byte %d)",
						 int( entities.Diagnostic( ).error ), entities.Diagnostic( ).entity,
						 entities.Diagnostic( ).offset );
		return;
	}
	mapSettings_t	   settings;
	idList<mapStart_t> starts;
	if ( !PrepareStarts( bsp, modelIndex, entities, starts, settings.geometry ) ) {
		return;
	}
	settings.entities	= &entities;
	settings.starts		= starts.Ptr( );
	settings.startCount = starts.Num( );
	unsigned char digest[ 32 ];
	idCrypto::SHA256( sourceBytes, size_t( bsp.FileBytes( ) ), digest );
	char		sourceHash[ 65 ];
	const char *hex = "0123456789abcdef";
	for ( int i = 0; i < 32; ++i ) {
		sourceHash[ i * 2 ]		= hex[ digest[ i ] >> 4 ];
		sourceHash[ i * 2 + 1 ] = hex[ digest[ i ] & 15 ];
	}
	sourceHash[ 64 ]		 = '\0';
	settings.sourceBspSha256 = sourceHash;
	const idStr base = idStr( "q3convert/" ) + stem;
	idStr		outputs[ 4 ];
	outputs[ 0 ] = idStr( "materials/" ) + base + ".mtr";
	outputs[ 1 ] = idStr( "maps/" ) + base + ".map";
	outputs[ 2 ] = idStr( "maps/" ) + base + ".entities.json";
	outputs[ 3 ] = idStr( "models/" ) + base + ".lwo";
	idStr	  pending[ 4 ];
	const int count = withModel ? 4 : 3;
	for ( int i = 0; i < count; ++i ) {
		pending[ i ] = outputs[ i ] + ".pending";
		if ( fileSystem->ReadFile( outputs[ i ], NULL ) >= 0 || fileSystem->ReadFile( pending[ i ], NULL ) >= 0 ) {
			common->Warning( "q3Convert: output set already exists: %s", outputs[ i ].c_str( ) );
			return;
		}
	}
	const idStr	  prefix	= idStr( "textures/" ) + base + "/collision";
	settings.materialPrefix = prefix.c_str( );
	settings.renderModel	= withModel ? outputs[ 3 ].c_str( ) : NULL;
	mapReport_t materialReport;
	mapReport_t mapReport;
	mapReport_t entityReport;
	lwoReport_t modelReport;
	bool		success = true;
	int			created = 0;
	for ( int i = 0; i < count && success; ++i ) {
		idFileLocal file( fileSystem->OpenFileWrite( pending[ i ] ) );
		if ( static_cast<idFile *>( file ) == NULL ) {
			common->Warning( "q3Convert: cannot open pending output %s", pending[ i ].c_str( ) );
			success = false;
			break;
		}
		++created;
		if ( i == 0 ) {
			success = WriteCollisionMaterials( *static_cast<idFile *>( file ), settings, materialReport );
		} else if ( i == 1 ) {
			success = WriteCollisionMap( bsp, modelIndex, *static_cast<idFile *>( file ), settings, mapReport );
			settings.geometry.limits.maximumReferences -= mapReport.references;
		} else if ( i == 2 ) {
			success = WriteEntityProvenance( *static_cast<idFile *>( file ), settings, entityReport );
			settings.geometry.limits.maximumReferences -= entityReport.references;
		} else {
			lwoSettings_t modelSettings;
			modelSettings.geometry = settings.geometry;
			success = WriteLwoModel( bsp, modelIndex, *static_cast<idFile *>( file ), modelSettings, modelReport );
		}
		if ( success ) {
			success = file->Sync( );
		}
	}
	int promoted = 0;
	for ( int i = 0; i < count && success; ++i ) {
		success = fileSystem->PromoteFile( pending[ i ], outputs[ i ] );
		if ( success ) {
			++promoted;
		}
	}
	if ( !success ) {
		for ( int i = 0; i < created; ++i ) {
			fileSystem->RemoveFileChecked( pending[ i ] );
		}
		for ( int i = 0; i < promoted; ++i ) {
			fileSystem->RemoveFileChecked( outputs[ i ] );
		}
		common->Warning(
			"q3Convert: native map export failed (materials %d, map %d, geometry %d, entities %d, model %d)",
			int( materialReport.error ), int( mapReport.error ), int( mapReport.geometry.error ),
			int( entityReport.error ), int( modelReport.error ) );
		return;
	}
	// Generated files did not exist during startup declaration discovery.
	declManager->RegisterDeclFolder( "materials/q3convert", ".mtr", DECL_MATERIAL );
	common->Printf( "q3Convert: wrote %s (%d brushes: %d opaque, %d non-opaque solid, %d filtered)\n",
					outputs[ 1 ].c_str( ), mapReport.brushes, mapReport.opaqueBrushes, mapReport.nonOpaqueBrushes,
					mapReport.filteredBrushes );
	common->Printf( "q3Convert: %d non-collision brushes, %d source portal volumes reported; native portals, "
					"surface collision, campaign entities and material conversion remain unqualified.\n",
					mapReport.nonCollisionBrushes, mapReport.sourceAreaPortals );
	common->Printf(
		"q3Convert: retained %d source entities / %d ordered pairs in %s; exported %d player-start markers.\n",
		entities.Count( ), entities.PairCount( ), outputs[ 2 ].c_str( ), mapReport.playerStarts );
}

void Convert_f( const idCmdArgs &args ) {
	if ( args.Argc( ) == 6 && idStr::Icmp( args.Argv( 1 ), "material" ) == 0 ) {
		ConvertMaterial( args );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "shader-info" ) == 0 ) {
		ShaderInfo( args );
		return;
	}
	const bool modelOnly = idStr::Icmp( args.Argv( 1 ), "model" ) == 0;
	const bool collision = idStr::Icmp( args.Argv( 1 ), "collision" ) == 0;
	const bool scene	 = idStr::Icmp( args.Argv( 1 ), "scene" ) == 0;
	const bool extract	 = idStr::Icmp( args.Argv( 1 ), "extract" ) == 0;
	if ( args.Argc( ) != 5 || ( !modelOnly && !collision && !scene && !extract ) ) {
		common->Printf( "q3Convert model|collision|scene <OS BSP path> <model index> <output stem>\n" );
		common->Printf( "q3Convert extract <OS PK3 path> <logical member> <output stem>\n" );
		common->Printf( "q3Convert shader-info <OS shader source path>\n" );
		common->Printf(
			"q3Convert material <retail base directory> <shader member or -> <shader name> <output stem>\n" );
		common->Printf(
			"Writes q3convert assets under fs_savepath; source materials and gameplay require conversion.\n" );
		return;
	}
	if ( !idGameDirPolicy::IsPortableSegment( args.Argv( 4 ) ) ) {
		common->Warning( "q3Convert: output stem must be one portable filename segment" );
		return;
	}
	if ( extract ) {
		ExtractArchive( args );
		return;
	}
	lwoSettings_t		  settings;
	idList<unsigned char> bytes;
	{
		idFileLocal input( fileSystem->OpenExplicitFileRead( args.Argv( 2 ) ) );
		if ( static_cast<idFile *>( input ) == NULL ) {
			common->Warning( "q3Convert: cannot open source BSP '%s'", args.Argv( 2 ) );
			return;
		}
		const int length = input->Length( );
		if ( length < 152 || uint64_t( length ) + 65536 > settings.geometry.limits.memoryLimit ) {
			common->Warning( "q3Convert: source length is invalid or exceeds the working-memory budget" );
			return;
		}
		bytes.SetNum( length );
		int read = 0;
		while ( read < length ) {
			const int remaining = length - read;
			const int wanted	= remaining < 1048576 ? remaining : 1048576;
			const int received	= input->Read( bytes.Ptr( ) + read, wanted );
			if ( received <= 0 || received > wanted ) {
				common->Warning( "q3Convert: incomplete source BSP read" );
				return;
			}
			read += received;
		}
	}
	bspView_t bsp;
	if ( !bsp.Open( bytes.Ptr( ), bytes.Num( ), settings.geometry.limits ) ) {
		common->Warning( "q3Convert: %s (lump %d, record %d)", bspView_t::ErrorText( bsp.Diagnostic( ).error ),
						 bsp.Diagnostic( ).lump, bsp.Diagnostic( ).record );
		return;
	}
	int model;
	if ( !ModelIndex( args.Argv( 3 ), bsp.RecordCount( LUMP_MODELS ), model ) ) {
		common->Warning( "q3Convert: invalid source model index" );
		return;
	}
	if ( !modelOnly ) {
		ExportMap( bsp, bytes.Ptr( ), model, args.Argv( 4 ), scene );
		return;
	}
	idStr output = "models/q3convert/";
	output += args.Argv( 4 );
	output += ".lwo";
	const idStr staged = output + ".pending";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( staged, NULL ) >= 0 ) {
		common->Warning( "q3Convert: destination or pending output already exists; refusing to overwrite it" );
		return;
	}
	lwoReport_t report;
	bool		success = false;
	{
		idFileLocal destination( fileSystem->OpenFileWrite( staged ) );
		if ( static_cast<idFile *>( destination ) == NULL ) {
			common->Warning( "q3Convert: cannot create pending model output" );
			return;
		}
		success = WriteLwoModel( bsp, model, *static_cast<idFile *>( destination ), settings, report );
		if ( success ) {
			success = destination->Sync( );
		}
	}
	if ( !success || !fileSystem->PromoteFile( staged, output ) ) {
		fileSystem->RemoveFileChecked( staged );
		common->Warning( "q3Convert: model export failed (format %d, geometry %d, surface %d)", int( report.error ),
						 int( report.geometry.error ), report.geometry.sourceIndex );
		return;
	}
	common->Printf( "q3Convert: wrote %s (%u vertices, %u triangles, %d materials)\n", output.c_str( ),
					unsigned( report.vertices ), unsigned( report.triangles ), report.materials );
	common->Printf( "q3Convert: native model export only; materials, scene collision, visibility and campaign remain "
					"unqualified.\n" );
}
} // namespace q3converter
