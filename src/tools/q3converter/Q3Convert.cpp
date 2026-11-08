// Native engine tool command, independent of campaign state.
#include "Q3Convert.h"
#include "Q3Lwo.h"
#include "../../framework/GameDirPolicy.h"

namespace q3converter {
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

void Convert_f( const idCmdArgs &args ) {
	if ( args.Argc( ) != 5 || idStr::Icmp( args.Argv( 1 ), "model" ) != 0 ) {
		common->Printf( "q3Convert model <OS BSP path> <model index> <output stem>\n" );
		common->Printf(
			"Writes models/q3convert/<stem>.lwo under fs_savepath; source materials require conversion.\n" );
		return;
	}
	if ( !idGameDirPolicy::IsPortableSegment( args.Argv( 4 ) ) ) {
		common->Warning( "q3Convert: output stem must be one portable filename segment" );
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
