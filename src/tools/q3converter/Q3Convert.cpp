// Native engine tool command, independent of campaign state.
#include "Q3Convert.h"
#include "Q3Lwo.h"
#include "Q3Map.h"
#include "Q3Archive.h"
#include "../../framework/GameDirPolicy.h"
#include "../../idlib/CryptoHash.h"

namespace q3converter {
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
	const bool modelOnly = idStr::Icmp( args.Argv( 1 ), "model" ) == 0;
	const bool collision = idStr::Icmp( args.Argv( 1 ), "collision" ) == 0;
	const bool scene	 = idStr::Icmp( args.Argv( 1 ), "scene" ) == 0;
	const bool extract	 = idStr::Icmp( args.Argv( 1 ), "extract" ) == 0;
	if ( args.Argc( ) != 5 || ( !modelOnly && !collision && !scene && !extract ) ) {
		common->Printf( "q3Convert model|collision|scene <OS BSP path> <model index> <output stem>\n" );
		common->Printf( "q3Convert extract <OS PK3 path> <logical member> <output stem>\n" );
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
