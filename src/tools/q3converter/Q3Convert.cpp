// Native engine tool command, independent of campaign state.
#include "Q3Convert.h"
#include "Q3Lwo.h"
#include "Q3Md3.h"
#include "Q3Map.h"
#include "Q3ArsenalPickups.h"
#include "Q3Proc.h"
#include "Q3Lights.h"
#include "Q3LightLayout.h"
#include "Q3BespinReceivers.h"
#include "Q3BespinGroups.h"
#include "Q3BespinRanking.h"
#include "Q3BespinShaping.h"
#include "Q3TriangleTrace.h"
#include "Q3SourceGrid.h"
#include "Q3SourceGridWrite.h"
#include "Q3Icarus.h"
#include "Q3Skeletal.h"
#include "Q3Archive.h"
#include "Q3Shader.h"
#include "Q3Material.h"
#include "Q3Assets.h"
#include "Q3ShaderLibrary.h"
#include "Q3DoorSoundSets.h"
#include "RavenFlags.h"
#include <minimp3.h>
#include "../../framework/GameDirPolicy.h"
#include "../../framework/Session_local.h"
#include "../../idlib/CryptoHash.h"
#include "../../renderer/Material.h"
#include "../../renderer/tr_local.h"
#include "../../imagetools/ImageTools.h"

namespace q3converter {

struct outputNamespace_t {
	const char *assets = "jk2";
	const char *maps   = "q3convert";

	idStr Assets( const char *directory ) const {
		return idStr( directory ) + "/" + assets + "/";
	}

	idStr Map( const char *stem ) const {
		return idStr( "maps/" ) + maps + "/" + stem;
	}
};

// Console commands run synchronously on the main thread. Restore the defaults
// after each invocation so batched conversions can use different namespaces.
static outputNamespace_t outputNamespace;

class outputNamespaceScope_t {
	const outputNamespace_t previous;

public:
	explicit outputNamespaceScope_t( const char *name ) : previous( outputNamespace ) {
		outputNamespace.assets = name;
		outputNamespace.maps   = name;
	}

	~outputNamespaceScope_t( ) {
		outputNamespace = previous;
	}
};

static const char *const CINEMATIC_HAND_DEFS	 = "def/cinematic_hand_props.def";
static const char *const CINEMATIC_COMLINK_MODEL = "models/jk2/cinematic_comlink.md5mesh";
static const char *const CINEMATIC_CRYSTAL_MODEL = "models/jk2/cinematic_crystal.md5mesh";

static bool HaveCinematicHandProp( const char *model ) {
	return fileSystem->ReadFile( CINEMATIC_HAND_DEFS, NULL ) > 0 && fileSystem->ReadFile( model, NULL ) > 0;
}

static bool HaveCinematic3Actors( ) {
	return fileSystem->ReadFile( "def/cinematic3_actors.def", NULL ) > 0 &&
		   fileSystem->ReadFile( "models/jk2/cinematic3_kyle.md5mesh", NULL ) > 0 &&
		   fileSystem->ReadFile( "models/jk2/cinematic3_jan.md5mesh", NULL ) > 0 &&
		   fileSystem->ReadFile( "models/jk2/cinematic3_mon_mothma.md5mesh", NULL ) > 0;
}

static int CompareArchiveNames( const idStr *a, const idStr *b ) {
	const int order = idStr::Icmp( a->c_str( ), b->c_str( ) );
	return order != 0 ? order : idStr::Cmp( a->c_str( ), b->c_str( ) );
}

static bool OpenSources( const char *base, assetSet_t &assets, const bspSettings_t &limits = bspSettings_t( ) ) {
	idList<idStr> files;
	if ( Sys_ListFiles( base, ".pk3", files ) <= 0 || files.Num( ) > 32 ) {
		common->Warning( "jkxQ3Convert: expected 1-32 source PK3 archives in %s", base );
		return false;
	}
	files.Sort( CompareArchiveNames );
	for ( int i = 0; i < files.Num( ); ++i ) {
		if ( i != 0 && idStr::Icmp( files[ i ], files[ i - 1 ] ) == 0 ) {
			common->Warning( "jkxQ3Convert: case-colliding source archive names" );
			return false;
		}
		const idStr path = idStr( base ) + "/" + files[ i ];
		idFileLocal file( fileSystem->OpenExplicitFileRead( path ) );
		if ( static_cast<idFile *>( file ) == NULL || !assets.Add( path, file->Length( ), limits ) ) {
			common->Warning( "jkxQ3Convert: source archive failed: %s (error %d)", path.c_str( ),
							 int( assets.Diagnostic( ).error ) );
			return false;
		}
	}
	return true;
}

static void HashSourceBytes( const unsigned char *bytes, size_t length, char hash[ 65 ] ) {
	unsigned char digest[ 32 ];
	idCrypto::SHA256( bytes, length, digest );
	const char *hex = "0123456789abcdef";
	for ( int i = 0; i < 32; ++i ) {
		hash[ i * 2 ]	  = hex[ digest[ i ] >> 4 ];
		hash[ i * 2 + 1 ] = hex[ digest[ i ] & 15 ];
	}
	hash[ 64 ] = '\0';
}

static void HashSourceBytes( const idList<unsigned char> &bytes, char hash[ 65 ] ) {
	HashSourceBytes( bytes.Ptr( ), bytes.Num( ), hash );
}

static bool ReadSourcePixels( assetSet_t &assets, const assetReference_t &reference, uint64_t available,
							  idList<unsigned char> &encoded, idList<byte> &pixels, int &width, int &height,
							  uint64_t &work, uint64_t &peak, uint64_t &imageWork,
							  const materialSettings_t &settings ) {
	encoded.Clear( );
	pixels.Clear( );
	const uint64_t limit = available < 64u * 1024u * 1024u ? available : 64u * 1024u * 1024u;
	if ( !assets.Read( reference, encoded, limit ) || assets.Diagnostic( ).references > work ) {
		common->Warning( "jkxQ3Convert: source image read failed or exceeded its work budget: %s", reference.name );
		return false;
	}
	work -= assets.Diagnostic( ).references;
	imageDecodeSettings_t limits;
	limits.memoryLimit = size_t( available );
	limits.maximumWork = imageWork;
	limits.cancelled   = settings.limits.cancelled;
	limits.context	   = settings.limits.context;
	imageDecodeDiagnostic_t diagnostic;
	const int				length	= int( strlen( reference.name ) );
	bool					decoded = false;
	if ( length >= 4 && idStr::Icmp( reference.name + length - 4, ".jpg" ) == 0 ) {
		decoded = R_DecodeJpegMemory( encoded.Ptr( ), encoded.Num( ), pixels, width, height, limits, diagnostic );
	} else if ( length >= 4 && idStr::Icmp( reference.name + length - 4, ".tga" ) == 0 ) {
		decoded = R_DecodeTgaMemory( encoded.Ptr( ), encoded.Num( ), pixels, width, height, limits, diagnostic );
	} else {
		common->Warning( "jkxQ3Convert: unsupported source image encoding: %s", reference.name );
		return false;
	}
	imageWork -= diagnostic.work;
	if ( diagnostic.peakWorkingBytes > peak ) {
		peak = diagnostic.peakWorkingBytes;
	}
	if ( !decoded ) {
		common->Warning( "jkxQ3Convert: source image decode failed (error %d): %s", int( diagnostic.error ),
						 reference.name );
	}
	return decoded;
}

static bool ExportEmissionMask( const char *base, const char *material, const char *output, const char *rampName = NULL,
								const float uv[ 2 ][ 3 ] = NULL ) {
	const emissionMaskSettings_t *profile = FindEmissionMaskSettings( material );
	char						  normalized[ 512 ];
	if ( profile == NULL || !archiveView_t::Normalize( output, normalized ) || strcmp( output, normalized ) != 0 ||
		 idStr::Cmpn( output, "textures/", 9 ) != 0 || !idStr( output ).CheckExtension( "tga" ) ||
		 fileSystem->ReadFile( output, NULL ) >= 0 ||
		 fileSystem->ReadFile( idStr( output ) + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: emission-mask requires a known profile and a new textures/*.tga output" );
		return false;
	}
	materialSettings_t	  settings;
	assetSet_t			  assets;
	assetReference_t	  reference;
	idList<unsigned char> encoded;
	idList<byte>		  pixels;
	int					  width		= 0;
	int					  height	= 0;
	uint64_t			  work		= settings.limits.maximumReferences;
	uint64_t			  imageWork = work;
	uint64_t			  peak		= 0;
	if ( !OpenSources( base, assets, settings.limits ) || assets.MemoryBytes( ) >= settings.limits.memoryLimit ||
		 !assets.Image( profile->sourceImage, reference ) ||
		 !ReadSourcePixels( assets, reference, settings.limits.memoryLimit - assets.MemoryBytes( ), encoded, pixels,
							width, height, work, peak, imageWork, settings ) ||
		 width <= 0 || height <= 0 || width > 65535 || height > 65535 ) {
		return false;
	}
	work					  = Min( work, imageWork );
	bspSettings_t  maskLimits = settings.limits;
	const uint64_t held		  = assets.MemoryBytes( ) + encoded.NumAllocated( );
	if ( held >= maskLimits.memoryLimit ) {
		return false;
	}
	maskLimits.memoryLimit -= size_t( held );
	if ( !GenerateEmissionMask( pixels, width, height, *profile, maskLimits, work ) ) {
		common->Warning( "jkxQ3Convert: emission mask generation failed or exhausted its budget" );
		return false;
	}
	if ( rampName != NULL ) {
		if ( !archiveView_t::Normalize( rampName, normalized ) || strcmp( rampName, normalized ) != 0 ||
			 !idStr( rampName ).CheckExtension( "tga" ) ) {
			return false;
		}
		idFileLocal input( fileSystem->OpenFileRead( rampName, false ) );
		if ( static_cast<idFile *>( input ) == NULL || input->Length( ) <= 0 || input->Length( ) > 64 * 1024 * 1024 ) {
			return false;
		}
		const uint64_t imageHeld = held + pixels.NumAllocated( ) + input->Length( );
		if ( imageHeld >= settings.limits.memoryLimit ) {
			return false;
		}
		idList<byte> encodedRamp;
		encodedRamp.SetNum( input->Length( ) );
		if ( input->Read( encodedRamp.Ptr( ), encodedRamp.Num( ) ) != encodedRamp.Num( ) ) {
			return false;
		}
		imageDecodeSettings_t decode;
		decode.memoryLimit = size_t( settings.limits.memoryLimit - imageHeld );
		decode.maximumWork = work;
		decode.cancelled   = settings.limits.cancelled;
		decode.context	   = settings.limits.context;
		imageDecodeDiagnostic_t diagnostic;
		idList<byte>			ramp;
		int						rampWidth  = 0;
		int						rampHeight = 0;
		if ( !R_DecodeTgaMemory( encodedRamp.Ptr( ), encodedRamp.Num( ), ramp, rampWidth, rampHeight, decode,
								 diagnostic ) ||
			 diagnostic.work > work ) {
			return false;
		}
		work -= diagnostic.work;
		if ( held + encodedRamp.NumAllocated( ) >= settings.limits.memoryLimit ) {
			return false;
		}
		maskLimits.memoryLimit = size_t( settings.limits.memoryLimit - held - encodedRamp.NumAllocated( ) );
		if ( !ComposeEmissionProjection( pixels, width, height, ramp, rampWidth, rampHeight, uv, maskLimits, work ) ) {
			return false;
		}
		pixels.Swap( ramp );
		width  = rampWidth;
		height = rampHeight;
	}
	byte header[ 18 ]	= { };
	header[ 2 ]			= 2;
	header[ 12 ]		= byte( width & 255 );
	header[ 13 ]		= byte( width >> 8 );
	header[ 14 ]		= byte( height & 255 );
	header[ 15 ]		= byte( height >> 8 );
	header[ 16 ]		= 32;
	header[ 17 ]		= 40;
	const idStr pending = idStr( output ) + ".pending";
	bool		success;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		success = static_cast<idFile *>( file ) != NULL && file->Write( header, sizeof( header ) ) == sizeof( header );
		// Grayscale RGB is also valid BGR; publish the whole image in one write.
		success = success && file->Write( pixels.Ptr( ), pixels.Num( ) ) == pixels.Num( );
		success = success && file->Sync( );
	}
	if ( !success || !fileSystem->PromoteFile( pending, output ) ) {
		fileSystem->RemoveFileChecked( pending );
		return false;
	}
	common->Printf(
		"jkxQ3Convert: emission mask %s: %dx%d, black <= %.3f, white >= %.3f, exponent %.3f, blur %.3f texels\n",
		output, width, height, profile->blackLevel, profile->whiteLevel, profile->exponent, profile->blurSigma );
	return true;
}

static bool ReadSkyImage( assetSet_t &assets, const assetReference_t &reference, uint64_t available,
						  idList<unsigned char> &encoded, idList<byte> &pixels, int &edge, uint64_t &work,
						  uint64_t &peak, uint64_t &imageWork, const materialSettings_t &settings ) {
	int width  = 0;
	int height = 0;
	if ( !ReadSourcePixels( assets, reference, available, encoded, pixels, width, height, work, peak, imageWork,
							settings ) ) {
		return false;
	}
	if ( width != height ) {
		common->Warning( "jkxQ3Convert: sky image is not square (%d x %d): %s", width, height, reference.name );
		return false;
	}
	edge = width;
	return true;
}

static bool WriteSquareTga( idFile &file, const byte *pixels, int edge, uint64_t &work, uint64_t &output,
							const materialSettings_t &settings ) {
	const uint64_t pixelCount = uint64_t( edge ) * uint64_t( edge );
	const uint64_t bytes	  = pixelCount * 4 + 18;
	if ( bytes > output || pixelCount > work ) {
		return false;
	}
	output -= bytes;
	work -= pixelCount;
	byte header[ 18 ] = { 0 };
	header[ 2 ]		  = 2;
	header[ 12 ]	  = byte( edge & 255 );
	header[ 13 ]	  = byte( edge >> 8 );
	header[ 14 ]	  = header[ 12 ];
	header[ 15 ]	  = header[ 13 ];
	header[ 16 ]	  = 32;
	header[ 17 ]	  = 40;
	if ( file.Write( header, sizeof( header ) ) != sizeof( header ) ) {
		return false;
	}
	idList<byte> row;
	row.SetNum( edge * 4 );
	for ( int y = 0; y < edge; ++y ) {
		if ( settings.limits.cancelled != NULL && settings.limits.cancelled( settings.limits.context ) ) {
			return false;
		}
		for ( int x = 0; x < edge; ++x ) {
			const byte *pixel = pixels + ( size_t( y ) * edge + x ) * 4;
			row[ x * 4 ]	  = pixel[ 2 ];
			row[ x * 4 + 1 ]  = pixel[ 1 ];
			row[ x * 4 + 2 ]  = pixel[ 0 ];
			row[ x * 4 + 3 ]  = pixel[ 3 ];
		}
		if ( file.Write( row.Ptr( ), row.Num( ) ) != row.Num( ) ) {
			return false;
		}
	}
	return file.Sync( );
}

// Native cube face orientation, in the same order as CF_NATIVE in R_LoadCubeImages.
static const char *const reflectionFaceNames[ 6 ] = { "px", "nx", "py", "ny", "pz", "nz" };

static bool ExportReflectionCube( assetSet_t &assets, const materialPlan_t &plan, const idStr &cubeRoot,
								  uint64_t imageLimit, int &created, uint64_t &work, uint64_t &output,
								  uint64_t &imageWork, const materialSettings_t &settings ) {
	constexpr int	   edge		   = 256;
	constexpr uint64_t facePixels  = edge * edge;
	constexpr uint64_t bufferBytes = facePixels * 4 + edge * 4;
	if ( imageLimit <= bufferBytes || imageWork < facePixels * 12 ) {
		return false;
	}
	assetReference_t reference;
	idList<byte>	 pixels;
	int				 width	= 0;
	int				 height = 0;
	uint64_t		 peak	= 0;
	{
		idList<byte> encoded;
		if ( !assets.Image( plan.nativeReflectionImage, reference ) || reference.builtin ||
			 !ReadSourcePixels( assets, reference, imageLimit - bufferBytes, encoded, pixels, width, height, work, peak,
								imageWork, settings ) ||
			 width <= 0 || height <= 0 || imageWork < facePixels * 12 ) {
			return false;
		}
	}
	const idVec3 centers[ 6 ] = { idVec3( 1, 0, 0 ),  idVec3( -1, 0, 0 ), idVec3( 0, 1, 0 ),
								  idVec3( 0, -1, 0 ), idVec3( 0, 0, 1 ),  idVec3( 0, 0, -1 ) };
	const idVec3 sAxes[ 6 ]	  = { idVec3( 0, 0, -1 ), idVec3( 0, 0, 1 ), idVec3( 1, 0, 0 ),
								  idVec3( 1, 0, 0 ),  idVec3( 1, 0, 0 ), idVec3( -1, 0, 0 ) };
	const idVec3 tAxes[ 6 ]	  = { idVec3( 0, -1, 0 ), idVec3( 0, -1, 0 ), idVec3( 0, 0, 1 ),
								  idVec3( 0, 0, -1 ), idVec3( 0, -1, 0 ), idVec3( 0, -1, 0 ) };
	idList<byte> facePixelsRgba;
	facePixelsRgba.SetNum( edge * edge * 4 );
	for ( int face = 0; face < 6; ++face ) {
		imageWork -= facePixels;
		for ( int y = 0; y < edge; ++y ) {
			if ( settings.limits.cancelled != NULL && settings.limits.cancelled( settings.limits.context ) ) {
				return false;
			}
			const float t = ( 2.0f * y + 1.0f ) / edge - 1.0f;
			for ( int x = 0; x < edge; ++x ) {
				const float s		  = ( 2.0f * x + 1.0f ) / edge - 1.0f;
				idVec3		direction = centers[ face ] + sAxes[ face ] * s + tAxes[ face ] * t;
				direction.Normalize( );
				// On an up-facing floor, Raven's wrapped UVs are half the reflection vector's XY.
				const int	u	   = int( ( 1.0f + 0.5f * direction.x ) * width ) % width;
				const int	v	   = int( ( 1.0f + 0.5f * direction.y ) * height ) % height;
				const byte *source = pixels.Ptr( ) + ( v * width + u ) * 4;
				byte	   *dest   = facePixelsRgba.Ptr( ) + ( y * edge + x ) * 4;
				for ( int channel = 0; channel < 3; ++channel ) {
					dest[ channel ] = byte( source[ channel ] * plan.nativeReflectionGain + 0.5f );
				}
				dest[ 3 ] = 255;
			}
		}
		const idStr pending = cubeRoot + "_" + reflectionFaceNames[ face ] + ".tga.pending";
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		if ( static_cast<idFile *>( file ) == NULL ) {
			return false;
		}
		++created;
		if ( !WriteSquareTga( *static_cast<idFile *>( file ), facePixelsRgba.Ptr( ), edge, imageWork, output,
							  settings ) ) {
			return false;
		}
	}
	return true;
}

static bool ExportSkyMaterial( assetSet_t &assets, const shaderView_t &source, const idList<unsigned char> &shaderBytes,
							   const materialPlan_t &plan, uint64_t otherHeld, const char *stem, idStr &nativeName,
							   idList<idStr> &owned, uint64_t &work, uint64_t &output, uint64_t &imageWork,
							   const materialSettings_t &settings ) {
	const uint64_t budget = materialSettings_t( ).limits.memoryLimit;
	const uint64_t held	  = assets.MemoryBytes( ) + otherHeld + source.MemoryBytes( ) + shaderBytes.NumAllocated( ) +
							uint64_t( owned.Num( ) + 16 ) * 1024 + 262144;
	if ( held >= budget ) {
		common->Warning( "jkxQ3Convert: sky metadata exceeds the working-memory budget" );
		return false;
	}
	assetReference_t references[ 6 ];
	int				 sizes[ 6 ];
	char			 hashes[ 6 ][ 65 ];
	bool			 fallback[ 6 ] = { false };
	idStr			 paths[ 9 ];
	const idStr		 cube	   = outputNamespace.Assets( "textures" ) + stem + "/sky";
	nativeName				   = outputNamespace.Assets( "textures" ) + stem + "/material";
	int					  edge = 0;
	uint64_t			  peak = 0;
	idList<unsigned char> encoded;
	idList<byte>		  pixels;
	for ( int face = 0; face < 6; ++face ) {
		const idStr requested = idStr( plan.skyBox ) + "_" + SourceSkyFaceName( face );
		if ( !assets.Image( requested, references[ face ] ) || references[ face ].builtin ) {
			if ( face == 0 ) {
				common->Warning( "jkxQ3Convert: missing first sky face: %s", requested.c_str( ) );
				return false;
			}
			references[ face ] = references[ face - 1 ];
			fallback[ face ]   = true;
		}
		if ( !ReadSkyImage( assets, references[ face ], budget - held, encoded, pixels, sizes[ face ], work, peak,
							imageWork, settings ) ) {
			return false;
		}
		HashSourceBytes( encoded, hashes[ face ] );
		if ( sizes[ face ] > edge ) {
			edge = sizes[ face ];
		}
		paths[ face ] = cube + "_" + NativeSkyFaceName( face ) + ".tga";
	}
	encoded.Clear( );
	pixels.Clear( );
	paths[ 6 ] = outputNamespace.Assets( "source" ) + stem + ".shader";
	paths[ 7 ] = outputNamespace.Assets( "source" ) + stem + ".sky.json";
	paths[ 8 ] = outputNamespace.Assets( "materials" ) + stem + ".mtr";
	for ( int i = 0; i < 9; ++i ) {
		if ( fileSystem->ReadFile( paths[ i ], NULL ) >= 0 ||
			 fileSystem->ReadFile( paths[ i ] + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: sky output already exists: %s", paths[ i ].c_str( ) );
			return false;
		}
	}
	int	  created  = 0;
	int	  promoted = 0;
	bool  success  = true;
	idStr report   = "{\n\"version\":1,\"projection\":\"native-camera-cube\",\"edge\":";
	report += va( "%d,\"faces\":[\n", edge );
	for ( int face = 0; face < 6 && success; ++face ) {
		int currentEdge = 0;
		if ( !ReadSkyImage( assets, references[ face ], budget - held, encoded, pixels, currentEdge, work, peak,
							imageWork, settings ) ) {
			success = false;
			break;
		}
		char hash[ 65 ];
		HashSourceBytes( encoded, hash );
		if ( strcmp( hash, hashes[ face ] ) != 0 || currentEdge != sizes[ face ] ) {
			common->Warning( "jkxQ3Convert: source sky image changed during export" );
			success = false;
			break;
		}
		byte	   *resized = NULL;
		const byte *image	= pixels.Ptr( );
		if ( currentEdge != edge ) {
			const uint64_t targetBytes = uint64_t( edge ) * edge * 4;
			const uint64_t preparation = held + encoded.NumAllocated( ) + pixels.NumAllocated( ) + targetBytes + 65536;
			if ( preparation > budget || targetBytes > imageWork ) {
				success = false;
				break;
			}
			imageWork -= targetBytes;
			if ( preparation - held > peak ) {
				peak = preparation - held;
			}
			resized = R_ResampleTexture( pixels.Ptr( ), currentEdge, currentEdge, edge, edge );
			if ( resized == NULL ) {
				success = false;
				break;
			}
			image = resized;
		}
		{
			idFileLocal file( fileSystem->OpenFileWrite( paths[ face ] + ".pending" ) );
			if ( static_cast<idFile *>( file ) == NULL ) {
				success = false;
			} else {
				++created;
				success = WriteSquareTga( *static_cast<idFile *>( file ), image, edge, imageWork, output, settings );
			}
		}
		if ( resized != NULL ) {
			R_StaticFree( resized );
		}
		if ( face != 0 ) {
			report += ",\n";
		}
		report += "{\"source\":\"";
		report += references[ face ].name;
		report += "\",\"sha256\":\"";
		report += hashes[ face ];
		report += "\",\"native\":\"";
		report += paths[ face ];
		report += va( "\",\"sourceEdge\":%d,\"fallback\":%s}", currentEdge, fallback[ face ] ? "true" : "false" );
	}
	encoded.Clear( );
	pixels.Clear( );
	report += va( "\n],\"peakWorkingBytes\":%llu}\n", static_cast<unsigned long long>( peak + held ) );
	for ( int i = 6; i < 9 && success; ++i ) {
		idFileLocal file( fileSystem->OpenFileWrite( paths[ i ] + ".pending" ) );
		if ( static_cast<idFile *>( file ) == NULL ) {
			success = false;
			break;
		}
		++created;
		if ( i == 8 ) {
			const char *resolved[ 6 ];
			for ( int face = 0; face < 6; ++face ) {
				resolved[ face ] = paths[ face ].c_str( );
			}
			materialSettings_t writing		 = settings;
			writing.limits.maximumReferences = work;
			writing.outputLimit				 = output < writing.outputLimit ? output : writing.outputLimit;
			materialDiagnostic_t diagnostic;
			success = WriteMaterial( source, plan, nativeName, resolved, 6, *static_cast<idFile *>( file ), writing,
									 diagnostic ) &&
					  file->Sync( );
			work -= diagnostic.references;
			output -= diagnostic.bytesWritten;
		} else {
			const shaderRecord_t *record = source.Shader( plan.sourceShader );
			const void			 *data =
				i == 6 ? static_cast<const void *>( shaderBytes.Ptr( ) + record->offset ) : report.c_str( );
			const int length = i == 6 ? record->length : report.Length( );
			success			 = uint64_t( length ) <= output && file->Write( data, length ) == length && file->Sync( );
			if ( success ) {
				output -= uint64_t( length );
			}
		}
	}
	for ( int i = 0; i < 9 && success; ++i ) {
		success = fileSystem->PromoteFile( paths[ i ] + ".pending", paths[ i ] );
		if ( success ) {
			++promoted;
		}
	}
	if ( success ) {
		const idMaterial *native = DeclManager_RegisterFile( paths[ 8 ], DECL_MATERIAL )
									   ? declManager->FindMaterial( nativeName, false )
									   : NULL;
		success = native != NULL && !native->TestMaterialFlag( MF_DEFAULTED ) && native->TestMaterialFlag( MF_SKY ) &&
				  native->Coverage( ) == MC_OPAQUE && native->GetNumStages( ) == 1 &&
				  idStr::Icmp( native->GetFileName( ), paths[ 8 ] ) == 0;
	}
	if ( !success ) {
		for ( int i = 0; i < created; ++i ) {
			fileSystem->RemoveFileChecked( paths[ i ] + ".pending" );
		}
		for ( int i = 0; i < promoted; ++i ) {
			fileSystem->RemoveFileChecked( paths[ i ] );
		}
		common->Warning( "jkxQ3Convert: sky export failed; owned incomplete outputs removed" );
		return false;
	}
	for ( int i = 0; i < 9; ++i ) {
		owned.Append( paths[ i ] );
	}
	common->Printf( "jkxQ3Convert: generated native sky material %s (6 faces, edge %d; source lighting retained, no "
					"lights generated)\n",
					nativeName.c_str( ), edge );
	return true;
}

static const uint64_t MAX_ROQ_BYTES = 32u * 1024u * 1024u;

struct roqInfo_t {
	unsigned int width		 = 0;
	unsigned int height		 = 0;
	unsigned int rate		 = 0;
	int			 frames		 = 0;
	int			 audioChunks = 0;
	int			 offset		 = 0;
};

static unsigned int RoqU16( const unsigned char *bytes ) {
	return unsigned( bytes[ 0 ] ) | unsigned( bytes[ 1 ] ) << 8;
}

static bool InspectRoq( const idList<unsigned char> &bytes, roqInfo_t &info, uint64_t &work ) {
	info = roqInfo_t( );
	if ( bytes.Num( ) < 8 || uint64_t( bytes.Num( ) ) > MAX_ROQ_BYTES ) {
		return false;
	}
	const unsigned char *data = bytes.Ptr( );
	info.rate				  = RoqU16( data + 6 );
	if ( RoqU16( data ) != 0x1084 || RoqU16( data + 2 ) != 0xffff || RoqU16( data + 4 ) != 0xffff || info.rate == 0 ||
		 info.rate > 120 ) {
		return false;
	}
	info.offset = 8;
	while ( info.offset < bytes.Num( ) ) {
		if ( work == 0 || bytes.Num( ) - info.offset < 8 ) {
			break;
		}
		--work;
		const unsigned char *chunk = data + info.offset;
		const unsigned int	 kind  = RoqU16( chunk );
		const unsigned int	 size  = RoqU16( chunk + 2 ) | RoqU16( chunk + 4 ) << 16;
		if ( size > unsigned( bytes.Num( ) - info.offset - 8 ) || size > 65536 ) {
			break;
		}
		if ( kind == 0x1001 && size == 8 && info.width == 0 ) {
			info.width	= RoqU16( chunk + 8 );
			info.height = RoqU16( chunk + 10 );
			if ( info.width == 0 || info.height == 0 || info.width > 2048 || info.height > 2048 ||
				 info.width % 16 != 0 || info.height % 16 != 0 || RoqU16( chunk + 12 ) != 8 ||
				 RoqU16( chunk + 14 ) != 4 || uint64_t( info.width / 16 ) * ( info.height / 16 ) * 20 + 64 > 32768 ) {
				break;
			}
		} else if ( kind == 0x1011 && info.width != 0 && size >= 2 ) {
			++info.frames;
		} else if ( ( kind == 0x1020 || kind == 0x1021 ) && size > 0 && ( kind == 0x1020 || size % 2 == 0 ) ) {
			++info.audioChunks;
		} else if ( kind != 0x1002 || info.width == 0 || size == 0 || size > 2560 ) {
			break;
		}
		info.offset += 8 + int( size );
	}
	return info.offset == bytes.Num( ) && info.frames > 0;
}

static materialCoverage_t PlannedCoverage( const materialPlan_t &plan ) {
	for ( int i = 0; i < plan.stages.Num( ); ++i ) {
		if ( plan.stages[ i ].alphaTest != MATERIAL_ALPHA_NONE ) {
			return MC_PERFORATED;
		}
	}
	return plan.translucent ? MC_TRANSLUCENT : MC_OPAQUE;
}

static bool IsOpaqueOccluder( const materialPlan_t &plan, materialCoverage_t coverage ) {
	return coverage == MC_OPAQUE && !plan.noShadows && !plan.nonSolid && !plan.sourceWater && !plan.sourceForcefield &&
		   !plan.sourcePolygonOffset && !plan.sourceSprite && !plan.sourceWaveDeform && !plan.sourceSky &&
		   !plan.sourceFog;
}

static bool ClassifyTriangleOccluder( const bspShader_t &shader, const shaderLibrary_t &library,
									  materialSettings_t settings, uint64_t &work, bool &opaque ) {
	opaque = false;
	if ( ( shader.surfaceFlags & ( raven::SURF_SKY | raven::SURF_NODRAW ) ) != 0 ||
		 ( shader.contents & ( raven::CONTENTS_FOG | raven::CONTENTS_SLIME | raven::CONTENTS_TRANSLUCENT ) ) != 0 ) {
		return true;
	}
	const libraryDefinition_t *definition = library.Definition( library.Find( shader.name ) );
	const libraryFile_t		  *file		  = definition != NULL ? library.File( definition->file ) : NULL;
	settings.limits.maximumReferences	  = work;
	settings.assumeZeroEntityTextureOffset = true;
	materialPlan_t		 plan;
	materialDiagnostic_t diagnostic;
	const bool planned = file != NULL ? PlanMaterial( file->view, definition->shader, settings, plan, diagnostic )
									  : PlanImplicitMaterial( shader.name, settings, plan, diagnostic );
	if ( !planned || diagnostic.references > work ) {
		common->Warning( "jkxQ3Convert: cannot classify triangle occluder '%s'", shader.name );
		return false;
	}
	work -= diagnostic.references;
	opaque = IsOpaqueOccluder( plan, PlannedCoverage( plan ) );
	return true;
}

static bool ExportMaterial( assetSet_t &assets, const shaderView_t &source, const idList<unsigned char> &shaderBytes,
							int shader, uint64_t otherHeld, const char *stem, idStr &nativeName, idList<idStr> &owned,
							uint64_t &remainingWork, uint64_t &remainingOutput, uint64_t &remainingImageWork,
							const char *implicitImage = NULL, const bspShader_t *compiledShader = NULL,
							bool actorFill = false, bool *opaqueOccluder = NULL, bool entityModeFrames = false,
							bool vertexAlphaIsOpaque = false, bool boundWorldMirror = false,
							bool noSelfShadow = false ) {
	if ( opaqueOccluder != NULL ) {
		*opaqueOccluder = false;
	}
	materialSettings_t settings;
	settings.noSelfShadow				   = noSelfShadow;
	settings.actorFill					   = actorFill;
	settings.entityModeFrames			   = entityModeFrames;
	settings.vertexAlphaIsOpaque		   = vertexAlphaIsOpaque;
	settings.boundWorldMirror			   = boundWorldMirror;
	settings.limits.maximumReferences	   = remainingWork;
	settings.assumeZeroEntityTextureOffset = compiledShader != NULL;
	const uint64_t	   globalBudget = settings.limits.memoryLimit;
	if ( assets.MemoryBytes( ) + otherHeld + 262144 >= globalBudget ) {
		common->Warning( "jkxQ3Convert: source archive metadata leaves no material working budget" );
		return false;
	}
	settings.limits.memoryLimit -= size_t( assets.MemoryBytes( ) + otherHeld + 262144 );
	materialPlan_t		 plan;
	materialDiagnostic_t diagnostic;
	const bool planned = implicitImage != NULL ? PlanImplicitMaterial( implicitImage, settings, plan, diagnostic )
											   : PlanMaterial( source, shader, settings, plan, diagnostic );
	if ( !planned ) {
		char operation[ 256 ] = { 0 };
		char materialName[ 512 ] = { 0 };
		source.CopyToken( diagnostic.token, operation, sizeof( operation ) );
		const shaderRecord_t *record = source.Shader( shader );
		if ( record != NULL ) {
			source.CopyToken( record->nameToken, materialName, sizeof( materialName ) );
		}
		common->Warning( "jkxQ3Convert: material '%s' planning failed (%d, line %d, token '%s')",
						 implicitImage != NULL ? implicitImage : materialName, int( diagnostic.error ), diagnostic.line,
						 operation );
		return false;
	}
	if ( plan.sourceFog && plan.stages.Num( ) == 0 ) {
		common->Warning( "jkxQ3Convert: source fog requires native volume binding (RGB %g %g %g, opaque depth %g)",
						 double( plan.fogColor[ 0 ] ), double( plan.fogColor[ 1 ] ), double( plan.fogColor[ 2 ] ),
						 double( plan.fogDepth ) );
		return false;
	}
	remainingWork -= diagnostic.references;
	if ( compiledShader != NULL && ( compiledShader->surfaceFlags & raven::SURF_SKY ) != 0 && !plan.sourceSky ) {
		common->Warning( "jkxQ3Convert: compiled sky requires a supported authored skybox definition" );
		return false;
	}
	if ( compiledShader != NULL ) {
		plan.surface = NativeRavenSurface( compiledShader->surfaceFlags );
		plan.noMarks = ( plan.surface.flags & SURFACE_NO_MARKS ) != 0;
	}
	if ( plan.implicitImage ) {
		common->Printf( "jkxQ3Convert: implicit image material %s (native relighting approximation)\n",
						plan.stages[ 0 ].image );
	}
	if ( plan.nativeBodyOverride ) {
		common->Printf( "jkxQ3Convert: composite shader excluded; native lit body uses %s\n", plan.stages[ 0 ].image );
	}
	if ( plan.sourceSky ) {
		return ExportSkyMaterial( assets, source, shaderBytes, plan, otherHeld, stem, nativeName, owned, remainingWork,
								  remainingOutput, remainingImageWork, settings );
	}
	const bool	   materialVideo = plan.stages.Num( ) == 1 && plan.stages[ 0 ].video;
	const uint64_t bookkeeping = uint64_t( MaterialImageCount( plan ) ) * 512 + uint64_t( owned.Num( ) );
	if ( bookkeeping > remainingWork ) {
		common->Warning( "jkxQ3Convert: material dependency bookkeeping exceeds remaining work budget" );
		return false;
	}
	remainingWork -= bookkeeping;
	const idStr prefix = outputNamespace.Assets( "textures" ) + stem + "/";
	nativeName		   = prefix + "material";
	idList<assetReference_t> images;
	idList<idStr>			 paths;
	idList<int>				 mountedGlowPhases;
	idList<int>				 imageForSlot;
	const int				 imageCount = MaterialImageCount( plan );
	imageForSlot.SetNum( imageCount );
	int slot = 0;
	for ( int i = 0; i < plan.stages.Num( ); ++i ) {
		for ( int frame = 0; frame < plan.stages[ i ].frameCount; ++frame ) {
			assetReference_t image;
			const bool		 inverseAlpha = plan.stages[ i ].inverseAlphaEmission;
			const char		*dependency = plan.stages[ i ].FrameImage( frame );
			const bool found = materialVideo ? assets.Find( dependency, image ) : assets.Image( dependency, image );
			if ( !found ) {
				common->Warning( "jkxQ3Convert: missing %s dependency %s", materialVideo ? "RoQ" : "image",
								 dependency );
				return false;
			}
			int selected = -1;
			for ( int j = 0; j < images.Num( ); ++j ) {
				if ( !inverseAlpha && mountedGlowPhases[ j ] < 0 && strcmp( images[ j ].name, image.name ) == 0 ) {
					selected = j;
					break;
				}
			}
			if ( selected < 0 ) {
				selected = images.Append( image );
				mountedGlowPhases.Append( inverseAlpha ? frame : -1 );
				if ( image.builtin ) {
					paths.Append( "_white" );
				} else if ( materialVideo ) {
					paths.Append( ( outputNamespace.Assets( "video" ) + "material/" ) + stem + ".roq" );
				} else if ( inverseAlpha ) {
					paths.Append( prefix + va( "emission_%02d.tga", frame ) );
				} else {
					idStr output = prefix;
					output += va( "image_%d", selected );
					output += image.name + strlen( image.name ) - 4;
					paths.Append( output );
				}
			}
			imageForSlot[ slot++ ] = selected;
		}
	}
	const idStr	  materialPath = outputNamespace.Assets( "materials" ) + stem + ".mtr";
	idList<idStr> outputs;
	for ( int i = 0; i < images.Num( ); ++i ) {
		if ( !images[ i ].builtin ) {
			outputs.Append( paths[ i ] );
		}
	}
	const bool	reflection	   = plan.nativeReflectionImage[ 0 ] != '\0';
	const idStr reflectionRoot = prefix + "reflection";
	if ( reflection ) {
		for ( int face = 0; face < 6; ++face ) {
			outputs.Append( reflectionRoot + "_" + reflectionFaceNames[ face ] + ".tga" );
		}
	}
	const idStr sourcePath = outputNamespace.Assets( "source" ) + stem + ( plan.implicitImage ? ".image" : ".shader" );
	outputs.Append( sourcePath );
	outputs.Append( materialPath );
	for ( int i = 0; i < outputs.Num( ); ++i ) {
		const idStr pending = outputs[ i ] + ".pending";
		if ( fileSystem->ReadFile( outputs[ i ], NULL ) >= 0 || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: material output set already exists: %s", outputs[ i ].c_str( ) );
			return false;
		}
	}
	// Account for all held parser/planner state before reading a dependency buffer.
	const uint64_t held =
		assets.MemoryBytes( ) + otherHeld + source.MemoryBytes( ) + uint64_t( shaderBytes.NumAllocated( ) ) +
		uint64_t( plan.stages.NumAllocated( ) ) * sizeof( materialStage_t ) + 262144 +
		uint64_t( owned.Num( ) + outputs.Num( ) + 16 ) * sizeof( idStr ) + uint64_t( outputs.Num( ) ) * 512;
	if ( held >= globalBudget ) {
		common->Warning( "jkxQ3Convert: material state exceeds the working-memory budget" );
		return false;
	}
	const uint64_t imageLimit = globalBudget - held < 64u * 1024u * 1024u ? globalBudget - held : 64u * 1024u * 1024u;
	idList<byte>	   glowPixels;
	mountedGlowFrame_t glowFrame  = { };
	uint64_t		   glowMemory = 0;
	if ( plan.mountedGlowImage[ 0 ] != '\0' ) {
		assetReference_t	  glow;
		idList<unsigned char> encoded;
		uint64_t			  peak = 0;
		if ( !assets.Image( plan.mountedGlowImage, glow ) ||
			 !ReadSourcePixels( assets, glow, imageLimit, encoded, glowPixels, glowFrame.width, glowFrame.height,
								remainingWork, peak, remainingImageWork, settings ) ) {
			common->Warning( "jkxQ3Convert: missing or invalid mounted glow image %s", plan.mountedGlowImage );
			return false;
		}
		glowFrame.rgba = glowPixels.Ptr( );
		glowMemory	   = glowPixels.NumAllocated( );
		if ( glowFrame.width < 1 || glowFrame.height < 1 || glowMemory >= imageLimit ) {
			return false;
		}
	}
	bool		   success	  = true;
	int			   created	  = 0;
	int			   promoted	  = 0;
	idList<unsigned char> bytes;
	idList<byte>		  mountedSkinPixels;
	int					  mountedWidth	= 0;
	int					  mountedHeight = 0;
	for ( int i = 0; i < images.Num( ) && success; ++i ) {
		if ( images[ i ].builtin ) {
			continue;
		}
		if ( mountedGlowPhases[ i ] >= 0 ) {
			uint64_t peak = 0;
			if ( mountedSkinPixels.Num( ) == 0 &&
				 ( !idStr::CheckExtension( images[ i ].name, ".tga" ) ||
				   !ReadSourcePixels( assets, images[ i ], imageLimit - glowMemory, bytes, mountedSkinPixels,
									  mountedWidth, mountedHeight, remainingWork, peak, remainingImageWork,
									  settings ) ||
				   bytes.Num( ) < 18 || bytes[ 16 ] != 32 || ( bytes[ 17 ] & 15 ) != 8 ) ) {
				common->Warning( "jkxQ3Convert: mounted glow requires an authored 8-bit skin alpha" );
				success = false;
				break;
			}
			idFileLocal file( fileSystem->OpenFileWrite( paths[ i ] + ".pending" ) );
			if ( static_cast<idFile *>( file ) == NULL ) {
				success = false;
				break;
			}
			++created;
			materialSettings_t maskSettings		  = settings;
			maskSettings.outputLimit			  = remainingOutput;
			maskSettings.limits.maximumReferences = remainingImageWork;
			glowFrame.phase						  = mountedGlowPhases[ i ];
			success = WriteInverseAlphaEmission( *static_cast<idFile *>( file ), mountedSkinPixels.Ptr( ),
												 mountedSkinPixels.Num( ), mountedWidth, mountedHeight, maskSettings,
												 diagnostic, &glowFrame ) &&
					  file->Sync( );
			remainingOutput -= diagnostic.bytesWritten;
			remainingImageWork -= diagnostic.references;
			continue;
		}
		const uint64_t dependencyLimit = materialVideo && MAX_ROQ_BYTES < imageLimit ? MAX_ROQ_BYTES : imageLimit;
		const uint64_t readLimit	   = remainingOutput < dependencyLimit ? remainingOutput : dependencyLimit;
		if ( !assets.Read( images[ i ], bytes, readLimit ) ) {
			success = false;
			break;
		}
		if ( assets.Diagnostic( ).references > remainingWork ) {
			success = false;
			break;
		}
		remainingWork -= assets.Diagnostic( ).references;
		if ( materialVideo ) {
			roqInfo_t info;
			if ( !InspectRoq( bytes, info, remainingWork ) || info.audioChunks != 0 || info.width > 512 ||
				 info.height > 512 ) {
				common->Warning( "jkxQ3Convert: unsupported material RoQ '%s' at byte %d", images[ i ].name,
								 info.offset );
				success = false;
				break;
			}
		}
		const idStr pending = paths[ i ] + ".pending";
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		if ( static_cast<idFile *>( file ) == NULL ) {
			success = false;
			break;
		}
		++created;
		success = file->Write( bytes.Ptr( ), bytes.Num( ) ) == bytes.Num( ) && file->Sync( );
		remainingOutput -= uint64_t( bytes.Num( ) );
	}
	bytes.Clear( );
	if ( success && reflection ) {
		success = ExportReflectionCube( assets, plan, reflectionRoot, imageLimit, created, remainingWork,
										remainingOutput, remainingImageWork, settings );
	}
	if ( success ) {
		const idStr pending = sourcePath + ".pending";
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		if ( static_cast<idFile *>( file ) == NULL ) {
			success = false;
		} else {
			++created;
			const shaderRecord_t *record = source.Shader( shader );
			const void			 *descriptor = plan.implicitImage
												   ? static_cast<const void *>( plan.stages[ 0 ].image )
												   : static_cast<const void *>( shaderBytes.Ptr( ) + record->offset );
			const int descriptorBytes = plan.implicitImage ? int( strlen( plan.stages[ 0 ].image ) ) : record->length;
			success					  = uint64_t( descriptorBytes ) <= remainingOutput &&
										file->Write( descriptor, descriptorBytes ) == descriptorBytes && file->Sync( );
			if ( success ) {
				remainingOutput -= uint64_t( descriptorBytes );
			}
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
			resolved.SetNum( imageCount );
			for ( int i = 0; i < imageCount; ++i ) {
				resolved[ i ] = paths[ imageForSlot[ i ] ].c_str( );
			}
			if ( reflection ) {
				resolved.Append( reflectionRoot.c_str( ) );
			}
			settings.limits.maximumReferences = remainingWork;
			if ( remainingOutput < settings.outputLimit ) {
				settings.outputLimit = remainingOutput;
			}
			success = WriteMaterial( source, plan, nativeName, resolved.Ptr( ), resolved.Num( ),
									 *static_cast<idFile *>( file ), settings, diagnostic ) &&
					  file->Sync( );
			remainingWork -= diagnostic.references;
			remainingOutput -= diagnostic.bytesWritten;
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
		common->Warning( "jkxQ3Convert: material output failed; incomplete owned outputs removed" );
		return false;
	}
	const idMaterial *native =
		DeclManager_RegisterFile( materialPath, DECL_MATERIAL ) ? declManager->FindMaterial( nativeName, false ) : NULL;
	const surfTypes_t  surfaceTypes[ SURFACE_TYPE_COUNT ] = { SURFTYPE_NONE,  SURFTYPE_WOOD,   SURFTYPE_METAL,
															  SURFTYPE_STONE, SURFTYPE_GLASS,  SURFTYPE_LIQUID,
															  SURFTYPE_FLESH, SURFTYPE_PLASTIC };
	const materialCoverage_t expectedCoverage					= PlannedCoverage( plan );
	if ( native == NULL || native->TestMaterialFlag( MF_DEFAULTED ) || native->Coverage( ) != expectedCoverage ||
		 native->GetSurfaceType( ) != surfaceTypes[ plan.surface.type ] ||
		 ( materialVideo && native->CinematicLength( ) <= 0 ) ||
		 idStr::Icmp( native->GetFileName( ), materialPath ) != 0 ) {
		for ( int i = 0; i < outputs.Num( ); ++i ) {
			fileSystem->RemoveFileChecked( outputs[ i ] );
		}
		common->Warning( "jkxQ3Convert: native material '%s' failed verification (coverage %d, expected %d)",
						 nativeName.c_str( ), native != NULL ? int( native->Coverage( ) ) : -1,
						 int( expectedCoverage ) );
		return false;
	}
	if ( opaqueOccluder != NULL ) {
		*opaqueOccluder = IsOpaqueOccluder( plan, expectedCoverage );
	}
	common->Printf(
		"jkxQ3Convert: native material parse verified (coverage %d, %d native stages, surface type %d, flags 0x%x)\n",
		int( native->Coverage( ) ), native->GetNumStages( ), int( native->GetSurfaceType( ) ),
		native->GetSurfaceFlags( ) );
	common->Printf( "jkxQ3Convert: generated native material %s (%d source stages, %d frame passes, %d unique image "
					"references, %d removed lightmap stages, "
					"%d retained lighting records, %d approximations)\n",
					nativeName.c_str( ), plan.stages.Num( ), imageCount, images.Num( ), plan.excludedLightmapStages,
					plan.retainedLightingLines, plan.approximations );
	if ( plan.replacedEnvironmentStages != 0 || plan.enabledDetailStages != 0 ) {
		common->Printf(
			"jkxQ3Convert: %d environment stages replaced by one native specular profile; %d detail stages enabled\n",
			plan.replacedEnvironmentStages, plan.enabledDetailStages );
	}
	if ( plan.excludedSurfaceSpriteStages != 0 ) {
		common->Printf( "jkxQ3Convert: %s keeps the base material and omits %d Raven surface-sprite stages\n",
						nativeName.c_str( ), plan.excludedSurfaceSpriteStages );
	}
	if ( plan.sourceFlare[ 0 ] != '\0' ) {
		common->Printf( "jkxQ3Convert: %s records flare '%s'; native flare rendering is unimplemented\n",
						nativeName.c_str( ), plan.sourceFlare );
	}
	owned.Resize( owned.Num( ) + outputs.Num( ) );
	for ( int i = 0; i < outputs.Num( ); ++i ) {
		owned.Append( outputs[ i ] );
	}
	return true;
}

static void ConvertMaterial( const idCmdArgs &args ) {
	if ( !idGameDirPolicy::IsPortableSegment( args.Argv( 5 ) ) ) {
		common->Warning( "jkxQ3Convert: material output stem must be one portable filename segment" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( args.Argv( 2 ), assets ) ) {
		return;
	}
	assetReference_t			 shaderReference;
	idList<unsigned char>		 explicitBytes;
	shaderView_t				 explicitSource;
	shaderLibrary_t				 library;
	const shaderView_t			*selectedSource = &explicitSource;
	const idList<unsigned char> *selectedBytes	= &explicitBytes;
	int							 shader			= -1;
	uint64_t					 libraryExtra	= 0;
	const char					*implicitImage	= NULL;
	if ( strcmp( args.Argv( 3 ), "-" ) == 0 ) {
		if ( !library.Open( assets ) ) {
			common->Warning( "jkxQ3Convert: shader library failed (%d, source %s, line %d)",
							 int( library.Diagnostic( ).error ), library.Diagnostic( ).source.name,
							 library.Diagnostic( ).shader.line );
			return;
		}
		const libraryDefinition_t *definition = library.Definition( library.Find( args.Argv( 4 ) ) );
		if ( definition == NULL ) {
			implicitImage = args.Argv( 4 );
			libraryExtra  = library.MemoryBytes( );
		} else {
			const libraryFile_t *file = library.File( definition->file );
			selectedSource			  = &file->view;
			selectedBytes			  = &file->bytes;
			shader					  = definition->shader;
			libraryExtra = library.MemoryBytes( ) - file->view.MemoryBytes( ) - uint64_t( file->bytes.NumAllocated( ) );
			common->Printf( "jkxQ3Convert: library selected %s definition %d (%d duplicate records in library)\n",
							file->source.name, shader, library.DuplicateCount( ) );
		}
	} else {
		if ( !assets.Find( args.Argv( 3 ), shaderReference ) ||
			 !assets.Read( shaderReference, explicitBytes, 16u * 1024u * 1024u ) ) {
			common->Warning( "jkxQ3Convert: shader source member is missing or unreadable" );
			return;
		}
		shaderSettings_t shaderSettings;
		shaderSettings.limits.memoryLimit -= size_t( assets.MemoryBytes( ) );
		if ( !explicitSource.Open( explicitBytes.Ptr( ), explicitBytes.Num( ), shaderSettings ) ) {
			common->Warning( "jkxQ3Convert: invalid source shader text (line %d)", explicitSource.Diagnostic( ).line );
			return;
		}
		shader = explicitSource.FindShader( args.Argv( 4 ) );
		if ( shader < 0 || explicitSource.FindShader( args.Argv( 4 ), shader ) >= 0 ) {
			common->Warning( "jkxQ3Convert: selected shader is missing or duplicated in the selected source file" );
			return;
		}
	}
	const shaderView_t			&source		 = *selectedSource;
	const idList<unsigned char> &shaderBytes = *selectedBytes;
	idStr						 nativeName;
	idList<idStr>				 owned;
	uint64_t					 remainingWork = materialSettings_t( ).limits.maximumReferences;
	remainingWork -= library.IsValid( ) ? library.Diagnostic( ).references : source.Diagnostic( ).references;
	uint64_t remainingOutput = 512u * 1024u * 1024u;
	uint64_t remainingImageWork = 512u * 1024u * 1024u;
	ExportMaterial( assets, source, shaderBytes, shader, libraryExtra, args.Argv( 5 ), nativeName, owned, remainingWork,
					remainingOutput, remainingImageWork, implicitImage );
}

static void ShaderInfo( const idCmdArgs &args ) {
	idFileLocal file( fileSystem->OpenExplicitFileRead( args.Argv( 2 ) ) );
	if ( static_cast<idFile *>( file ) == NULL ) {
		common->Warning( "jkxQ3Convert: cannot open shader source '%s'", args.Argv( 2 ) );
		return;
	}
	shaderSettings_t settings;
	const int		 length = file->Length( );
	if ( length < 0 || length > settings.maximumInputBytes ) {
		common->Warning( "jkxQ3Convert: shader input exceeds its file budget" );
		return;
	}
	idList<unsigned char> bytes;
	bytes.SetNum( length );
	if ( file->Read( bytes.Ptr( ), length ) != length ) {
		common->Warning( "jkxQ3Convert: incomplete shader source read" );
		return;
	}
	shaderView_t source;
	if ( !source.Open( bytes.Ptr( ), bytes.Num( ), settings ) ) {
		common->Warning( "jkxQ3Convert: shader decode failed (%d, byte %d, line %d)", int( source.Diagnostic( ).error ),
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
	common->Printf( "jkxQ3Convert: shader source decoded: %d definitions, %d stages, %d directive lines, %d tokens\n",
					source.Count( ), source.StageCount( ), source.DirectiveCount( ), source.TokenCount( ) );
	common->Printf(
		"jkxQ3Convert: retained %d surface-light, %d sun and %d other lighting metadata lines; native materials "
		"and light entities are not generated by shader-info.\n",
		surfaceLights, suns, otherLighting );
}

static void ExtractArchive( const idCmdArgs &args ) {
	const idStr output	= idStr( "source/jk2/" ) + args.Argv( 4 ) + ".bin";
	const idStr pending = output + ".pending";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: archive destination already exists: %s", output.c_str( ) );
		return;
	}
	idFileLocal source( fileSystem->OpenExplicitFileRead( args.Argv( 2 ) ) );
	if ( static_cast<idFile *>( source ) == NULL ) {
		common->Warning( "jkxQ3Convert: cannot open source PK3 '%s'", args.Argv( 2 ) );
		return;
	}
	archiveView_t archive;
	if ( !archive.Open( args.Argv( 2 ), source->Length( ) ) ) {
		common->Warning( "jkxQ3Convert: PK3 indexing failed (%d, entry %d)", int( archive.Diagnostic( ).error ),
						 archive.Diagnostic( ).ordinal );
		return;
	}
	const int			  selected = archive.Find( args.Argv( 3 ) );
	idList<unsigned char> bytes;
	if ( !archive.Read( selected, bytes ) ) {
		common->Warning( "jkxQ3Convert: PK3 member read failed (%d, entry %d)", int( archive.Diagnostic( ).error ),
						 archive.Diagnostic( ).ordinal );
		return;
	}
	bool success = false;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		if ( static_cast<idFile *>( file ) == NULL ) {
			common->Warning( "jkxQ3Convert: cannot create pending archive output" );
			return;
		}
		success = file->Write( bytes.Ptr( ), bytes.Num( ) ) == bytes.Num( ) && file->Sync( );
	}
	if ( !success || !fileSystem->PromoteFile( pending, output ) ) {
		fileSystem->RemoveFileChecked( pending );
		common->Warning( "jkxQ3Convert: archive member write failed" );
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
	common->Printf(
		"jkxQ3Convert: extracted %s to %s (%d bytes, SHA-256 %s; %d indexed files, %d duplicate overrides)\n",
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

struct cinematicAudioSource_t {
	int			entity;
	const char *classname;
	const char *alias;
	const char *sourceKey;
	const char *sourceValue;
	const char *sample;
	int			flags;
	bool		music;
};

static const cinematicAudioSource_t *KejimAudioSource( int index ) {
	static const cinematicAudioSource_t sources[] = {
		{ 1, "target_play_music", "restart_music02", "music", "kejim_base", "music/kejim_base/kejimbase_explore.mp3", 0,
		  true },
		{ 37, "target_play_music", "music02", "music", "music/in_game_cutscenes/cin_02",
		  "music/in_game_cutscenes/cin_02.mp3", 0, true },
		{ 146, "target_speaker", "conr_run", "noise", "sound/movers/switches/switch1.mp3",
		  "sound/movers/switches/switch1.mp3", 0, false },
		{ 49, "target_speaker", "rotate_sound", "noise", "sound/movers/doors/door_large_05.mp3",
		  "sound/movers/doors/door_large_05.mp3", 0, false },
		{ 56, "target_speaker", "sound_level1", "noise", "sound/movers/objects/crystalpods_level1.wav",
		  "sound/movers/objects/crystalpods_level1.wav", 2, false },
		{ 326, "target_speaker", "defense_alarm_sound", "noise", "sound/ambience/prototype/alarm1.mp3",
		  "sound/ambience/prototype/alarm1.mp3", 2, false },
		{ 644, "target_speaker", "alarm_speaker", "noise", "sound/ambience/prototype/alarm1.wav",
		  "sound/ambience/prototype/alarm1.mp3", 2, false },
		{ 866, "target_speaker", "core_energy_sound", "noise", "sound/effects/electric_beam_lp.wav",
		  "sound/effects/electric_beam_lp.wav", 2, false },
		{ 1618, "target_speaker", "sound_level2", "noise", "sound/movers/objects/crystalpods_level2.wav",
		  "sound/movers/objects/crystalpods_level2.wav", 2, false },
		{ 1651, "target_speaker", "extend_sound", "noise", "sound/movers/doors/door_medium_01.mp3",
		  "sound/movers/doors/door_medium_01.mp3", 0, false },
		{ 1716, "target_speaker", "cin2_bridgenoise2", "noise", "sound/ambience/doomgiver/doom_interior.wav",
		  "sound/ambience/doomgiver/doom_interior.wav", 10, false },
		{ 1717, "target_speaker", "cin2_bridgenoise", "noise", "sound/ambience/doomgiver/doom_bridge.wav",
		  "sound/ambience/doomgiver/doom_bridge.wav", 6, false },
		{ 1779, "target_speaker", "sound1", "noise", "sound/effects/explode10.wav", "sound/effects/explode10.wav", 4,
		  false },
		{ 96, "target_speaker", "gen_fx", "noise", "sound/ambience/cairn/cairn_zap.wav",
		  "sound/ambience/cairn/cairn_zap.wav", 2, false },
		{ 6, "target_speaker", "generator_force_field", "noise", "sound/movers/doors/forcefield_lp.wav",
		  "sound/movers/doors/forcefield_lp.wav", 1, false },
		{ 1843, "target_speaker", "generator_force_field", "noise", "sound/movers/doors/forcefield_off.mp3",
		  "sound/movers/doors/forcefield_off.mp3", 8, false },
		{ 1845, "target_speaker", "exit_force_field", "noise", "sound/movers/doors/forcefield_lp.wav",
		  "sound/movers/doors/forcefield_lp.wav", 1, false },
	};
	for ( int i = 0; i < int( sizeof( sources ) / sizeof( sources[ 0 ] ) ); ++i ) {
		if ( sources[ i ].entity == index ) {
			return &sources[ i ];
		}
	}
	return NULL;
}

static bool RunnerText( const entityView_t &entities, int index, const char *key, char *out, int capacity );

static bool PrepareStarts( const bspView_t &bsp, int modelIndex, const entityView_t &entities,
						   idList<mapStart_t> &starts, geometrySettings_t &geometry, bool jk2Campaign ) {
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
		common->Warning( "jkxQ3Convert: source entity/start metadata exceeds the working-memory budget" );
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
			common->Warning( "jkxQ3Convert: invalid player-start pose at source entity %d", i );
			return false;
		}
		const idMat3 axis = idAngles( angles[ 0 ], angles[ 1 ], angles[ 2 ] ).ToMat3( );
		memcpy( start.rotation, axis.ToFloatPtr( ), sizeof( start.rotation ) );
		if ( jk2Campaign &&
			 !RunnerText( entities, i, "target", start.campaignTarget, sizeof( start.campaignTarget ) ) ) {
			common->Warning( "jkxQ3Convert: invalid player-start target at source entity %d", i );
			return false;
		}
	}
	geometry.limits.memoryLimit -= size_t( held );
	geometry.limits.maximumReferences -= entities.Diagnostic( ).references;
	return true;
}

static const uint64_t RUNNER_SCRATCH_BYTES = 20u * 1024u * 1024u;
static const int	  RUNNER_LIMIT		   = 1024;
static const int	  RUNNER_SCRIPT_LIMIT  = 2 * 1024 * 1024;
static const int	  COMBAT_POINT_LIMIT   = 1024;

struct icarusSoundEntry_t {
	assetReference_t reference;
	idStr			 path;
	icarusSoundMode_t mode;
	bool			 music = false;
	bool			  looping = false;
};

static const int ICARUS_SOUND_LIMIT = 256;

struct campaignSoundContext_t {
	const assetSet_t		   &assets;
	const char				   *stem;
	idList<icarusSoundEntry_t> &entries;
};

struct campaignRunners_t {
	idList<mapScriptRunner_t> entries;
	idFile_Memory			  script;
	idList<icarusSoundEntry_t> sounds;
	idStr					   ambienceEntities;
	const char				  *playerDefinition = NULL;
};

static bool ResolveIcarusSound( const assetSet_t &assets, const char *sample, assetReference_t &reference );
static bool ExportResolvedSound( assetSet_t &assets, const assetReference_t &reference, const idStr &output,
								 uint64_t inputLimit = 16u * 1024u * 1024u, uint64_t *outputBudget = NULL,
								 uint64_t *workBudget = NULL, bool expandPcm8 = false );

static bool ExportIcarusSoundShader( const idStr &sample, idStr &output, uint64_t &outputBudget, bool music = false,
									 bool globalVoice = false, bool looping = false );
static bool ExportJK2SceneCaptions( assetSet_t &assets, const char *sourceBsp, const char *stem,
									const idList<icarusSoundEntry_t> &sounds, idStrList &owned );
static bool PublishGeneratedFile( const idStr &output, const void *data, int length );

struct localSoundSet_t {
	idStr	  name;
	idStr	  loop;
	idStrList oneShots;
	int		  radius		= 250;
	int		  minimumWait	= 10;
	int		  maximumWait	= 25;
	int		  minimumVolume = 255;
	int		  maximumVolume = 255;
	bool	  exported		= false;
};

static bool ReadLocalSoundSets( assetSet_t &assets, idList<localSoundSet_t> &sets ) {
	assetReference_t	  source;
	idList<unsigned char> bytes;
	if ( !assets.Find( "sound/sound.txt", source ) || !assets.Read( source, bytes, 1024u * 1024u ) || !bytes.Num( ) ) {
		return false;
	}
	bytes.Append( 0 );
	idLexer lexer( LEXFL_ALLOWPATHNAMES | LEXFL_NOFATALERRORS );
	if ( !lexer.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, source.name ) ) {
		return false;
	}
	localSoundSet_t *set = NULL;
	idToken			 key;
	while ( lexer.ReadToken( &key ) ) {
		if ( key.Icmp( "generalSet" ) == 0 || key.Icmp( "bmodelSet" ) == 0 ) {
			set = NULL;
		} else if ( key.Icmp( "localSet" ) == 0 ) {
			idToken name;
			if ( sets.Num( ) >= 512 || !lexer.ReadTokenOnLine( &name ) ||
				 !idGameDirPolicy::IsPortableSegment( name ) ) {
				return false;
			}
			set		  = &sets.Alloc( );
			set->name = name;
		} else if ( set != NULL ) {
			if ( key.Icmp( "subWaves" ) == 0 || key.Icmp( "loopedWave" ) == 0 ) {
				idToken sample;
				if ( !lexer.ReadTokenOnLine( &sample ) ) {
					return false;
				}
				if ( key.Icmp( "loopedWave" ) == 0 ) {
					set->loop = idStr( "sound/" ) + sample;
				} else {
					const idStr directory = idStr( "sound/" ) + sample + "/";
					while ( lexer.ReadTokenOnLine( &sample ) && sample != ";" ) {
						if ( set->oneShots.Num( ) >= 16 ) {
							return false;
						}
						set->oneShots.Append( directory + sample );
					}
				}
			} else if ( key.Icmp( "radius" ) == 0 ) {
				set->radius = lexer.ParseInt( );
			} else if ( key.Icmp( "timeBetweenWaves" ) == 0 ) {
				set->minimumWait = lexer.ParseInt( );
				set->maximumWait = lexer.ParseInt( );
			} else if ( key.Icmp( "volRange" ) == 0 ) {
				set->minimumVolume = lexer.ParseInt( );
				set->maximumVolume = lexer.ParseInt( );
			}
		}
		lexer.SkipRestOfLine( );
	}
	return !lexer.HadError( );
}

static bool PublishLocalSound( assetSet_t &assets, const idStr &name, const idStrList &samples, bool looping,
							   const localSoundSet_t &set, uint64_t &outputBudget, uint64_t &work, idStrList &owned ) {
	const float gain = float( set.minimumVolume + set.maximumVolume ) / 510.0f;
	idStr		decl = va( "%s\n{\nminDistance %.3f\nmaxDistance %d\nvolume %.3f\n", name.c_str( ),
						   double( set.radius * 0.5f ), set.radius, looping ? 1.0 : double( gain ) );
	if ( looping ) {
		decl += "looping\n";
	}
	for ( int i = 0; i < samples.Num( ); ++i ) {
		assetReference_t source;
		const idStr		 path = va( "sound/jk2/%s_%d.wav", name.c_str( ), i );
		if ( !ResolveIcarusSound( assets, samples[ i ], source ) ||
			 !ExportResolvedSound( assets, source, path, 16u * 1024u * 1024u, &outputBudget, &work ) ) {
			common->Warning( "jkxQ3Convert: cannot export local ambient sample '%s'", samples[ i ].c_str( ) );
			return false;
		}
		owned.Append( path );
		decl += path + "\n";
	}
	decl += "}\n";
	const idStr path = idStr( "sound/" ) + name + ".sndshd";
	if ( uint64_t( decl.Length( ) ) > outputBudget || fileSystem->ReadFile( path, NULL ) >= 0 ||
		 !PublishGeneratedFile( path, decl.c_str( ), decl.Length( ) ) ) {
		return false;
	}
	outputBudget -= uint64_t( decl.Length( ) );
	owned.Append( path );
	return true;
}

static bool ExportLocalAmbience( const bspView_t &bsp, assetSet_t &assets, const char *stem, idStr &entitiesText,
								 uint64_t &outputBudget, uint64_t &work, idStrList &owned ) {
	entityView_t	 entities;
	entitySettings_t settings;
	settings.limits.memoryLimit		  = size_t( bsp.FileBytes( ) ) + 8u * 1024u * 1024u;
	settings.limits.maximumReferences = work;
	if ( !entities.Open( bsp, settings ) ) {
		common->Warning( "jkxQ3Convert: cannot read local ambient speaker entities (error %d)",
						 int( entities.Diagnostic( ).error ) );
		return false;
	}
	work -= entities.Diagnostic( ).references;
	idList<localSoundSet_t> sets;
	bool					loadedSets = false;
	int						count	   = 0;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *classname = entities.Find( i, "classname" );
		const entityString_t *soundSet	= entities.Find( i, "soundSet" );
		if ( classname == NULL || soundSet == NULL || !entities.Equal( *classname, "target_speaker" ) ) {
			continue;
		}
		if ( !loadedSets ) {
			if ( !ReadLocalSoundSets( assets, sets ) ) {
				common->Warning( "jkxQ3Convert: cannot read retail local ambient sound sets" );
				return false;
			}
			loadedSets = true;
		}
		float origin[ 3 ];
		bool  found;
		if ( !entities.Vector( i, "origin", origin, found ) || !found || count >= 1024 ) {
			common->Warning( "jkxQ3Convert: invalid local ambient speaker %d or speaker limit exceeded", i );
			return false;
		}
		int index = 0;
		while ( index < sets.Num( ) && !entities.Equal( *soundSet, sets[ index ].name ) ) {
			++index;
		}
		if ( index == sets.Num( ) ) {
			common->Warning( "jkxQ3Convert: source speaker %d has no local sound set", i );
			continue;
		}
		localSoundSet_t &set  = sets[ index ];
		const idStr		 name = va( "%s_ambient_%d", stem, index );
		if ( !set.exported ) {
			if ( set.radius <= 0 || set.radius > 8192 || set.minimumWait < 0 || set.maximumWait < set.minimumWait ||
				 set.maximumWait > 600 || set.minimumVolume < 0 || set.maximumVolume < set.minimumVolume ||
				 set.maximumVolume > 255 ||
				 ( set.oneShots.Num( ) && ( set.minimumWait == 0 || set.maximumVolume == 0 ) ) ) {
				common->Warning( "jkxQ3Convert: invalid local sound set '%s'", set.name.c_str( ) );
				return false;
			}
			if ( !set.loop.IsEmpty( ) ) {
				idStrList sample;
				sample.Append( set.loop );
				if ( !PublishLocalSound( assets, name + "_loop", sample, true, set, outputBudget, work, owned ) ) {
					return false;
				}
			}
			if ( set.oneShots.Num( ) && !PublishLocalSound( assets, name + "_oneshot", set.oneShots, false, set,
															outputBudget, work, owned ) ) {
				return false;
			}
			set.exported = true;
		}
		for ( int part = 0; part < 2; ++part ) {
			const bool looping = part == 0;
			if ( looping ? set.loop.IsEmpty( ) : set.oneShots.Num( ) == 0 ) {
				continue;
			}
			const char *suffix = looping ? "loop" : "oneshot";
			entitiesText += va( "{\n\"classname\" \"speaker\"\n\"name\" \"q3_local_ambient_%d_%s\"\n"
								"\"q3_source_entity\" \"%d\"\n\"origin\" \"%.9g %.9g %.9g\"\n\"s_shader\" \"%s_%s\"\n"
								"\"s_looping\" \"%d\"\n",
								i, suffix, i, double( origin[ 0 ] ), double( origin[ 1 ] ), double( origin[ 2 ] ),
								name.c_str( ), suffix, int( looping ) );
			if ( !looping ) {
				entitiesText +=
					va( "\"wait\" \"%.1f\"\n\"random\" \"%.1f\"\n", 0.5 * ( set.maximumWait + set.minimumWait ),
						0.5 * ( set.maximumWait - set.minimumWait ) );
			}
			entitiesText += "}\n";
		}
		++count;
	}
	common->Printf( "jkxQ3Convert: exported %d local ambient source speakers\n", count );
	return true;
}

struct campaignRunContext_t {
	assetSet_t &assets;
	uint64_t   &work;
};

static bool LoadCampaignIcarusRun( const char *path, idList<unsigned char> &bytes, int maximumBytes, void *context ) {
	campaignRunContext_t &campaign = *static_cast<campaignRunContext_t *>( context );
	assetReference_t	  reference;
	if ( !campaign.assets.Find( path, reference ) ||
		 !campaign.assets.Read( reference, bytes, uint64_t( maximumBytes ) ) ) {
		return false;
	}
	const uint64_t archiveWork = campaign.assets.Diagnostic( ).references;
	if ( archiveWork > campaign.work ) {
		return false;
	}
	campaign.work -= archiveWork;
	return true;
}

static bool CollectCampaignAudio( campaignSoundContext_t &campaign, const char *sample, icarusSoundMode_t mode,
								  bool music, char ( &path )[ 128 ], bool looping = false ) {
	assetReference_t reference;
	if ( strlen( campaign.stem ) > 100 || ( music ? !campaign.assets.Find( sample, reference )
												  : !ResolveIcarusSound( campaign.assets, sample, reference ) ) ) {
		return false;
	}
	int index = 0;
	for ( ; index < campaign.entries.Num( ); ++index ) {
		const assetReference_t &previous = campaign.entries[ index ].reference;
		if ( previous.archive == reference.archive && previous.entry == reference.entry &&
			 campaign.entries[ index ].mode == mode && campaign.entries[ index ].music == music &&
			 campaign.entries[ index ].looping == looping ) {
			break;
		}
	}
	idStr::snPrintf( path, sizeof( path ), "sound/jk2/%s_cue_%d", campaign.stem, index );
	if ( index == campaign.entries.Num( ) ) {
		if ( index >= ICARUS_SOUND_LIMIT ) {
			return false;
		}
		icarusSoundEntry_t entry = { reference, idStr( path ) + ".wav", mode, music, looping };
		campaign.entries.Append( entry );
	}
	return true;
}

static bool AdmitMissingKejimPatrolVoice( const char *sample, int offset, char ( &path )[ 128 ] ) {
	if ( offset != 107 || idStr::Icmp( sample, "sound/chars/st3/misc/30st3047.mp3" ) != 0 ) {
		return false;
	}
	path[ 0 ] = '\0';
	common->Warning( "jkxQ3Convert: missing retail patrol voice '%s' at byte %d; completing the voice task silently",
					 sample, offset );
	return true;
}

static bool CollectCampaignSound( const char *sample, int offset, icarusSoundMode_t mode, char ( &path )[ 128 ],
								  void *context ) {
	return CollectCampaignAudio( *static_cast<campaignSoundContext_t *>( context ), sample, mode, false, path ) ||
		   AdmitMissingKejimPatrolVoice( sample, offset, path );
}

static bool RunnerText( const entityView_t &entities, int index, const char *key, char *out, int capacity ) {
	out[ 0 ]					= '\0';
	const entityString_t *value = entities.Find( index, key );
	if ( value != NULL && !entities.CopyString( *value, out, capacity ) ) {
		return false;
	}
	for ( const char *at = out; *at != '\0'; ++at ) {
		if ( *at < 32 || *at > 126 || *at == '"' || *at == '\\' ) {
			return false;
		}
	}
	return true;
}

static bool CollectDoorSounds( const doorSoundLibrary_t &library, const char *name, mapScriptRunner_t &runner,
							   campaignSoundContext_t &sounds, bool loopMovement ) {
	const doorSoundSet_t *set = library.Find( name );
	if ( set == NULL ) {
		return false;
	}
	for ( int cue = 0; cue < DOOR_SOUND_CUE_COUNT; ++cue ) {
		const idStr &sample = set->samples[ cue ];
		if ( !sample.IsEmpty( ) && !CollectCampaignAudio( sounds, sample.c_str( ), ICARUS_SOUND_DEFAULT, false,
														  runner.doorSounds[ cue ], loopMovement && cue == 1 ) ) {
			return false;
		}
	}
	return true;
}

static bool CanonicalIcarusPath( const char *value, idStr &path ) {
	char normalized[ 512 ];
	if ( !CanonicalIcarusPath( value, normalized ) ) {
		return false;
	}
	path = normalized;
	return true;
}

static int NavGoalSize( const entityView_t &entities, const entityString_t &classname ) {
	const char *const classes[] = { "waypoint_navgoal", "waypoint_navgoal_8", "waypoint_navgoal_4",
									"waypoint_navgoal_2", "waypoint_navgoal_1" };
	const int		  sizes[]	= { 16, 8, 4, 2, 1 };
	for ( int i = 0; i < 5; ++i ) {
		if ( entities.Equal( classname, classes[ i ] ) ) {
			return sizes[ i ];
		}
	}
	return 0;
}

// A converted chair is shared by every mounted emplacement in a scene.
static bool ReadEmplacedTags( assetSet_t &assets, uint64_t available, uint64_t &work,
							  mapEmplacedTag_t ( &tags )[ 3 ] ) {
	const int maximumInput = 1024 * 1024;
	if ( available < 4u * maximumInput || work < 4u * maximumInput ||
		 fileSystem->ReadFile( "models/jk2/turret_chair.md5mesh", NULL ) <= 0 ||
		 fileSystem->ReadFile( "models/jk2/turret_chair_idle.md5anim", NULL ) <= 0 ) {
		return false;
	}
	work -= 4u * maximumInput;
	assetReference_t	  meshRef;
	assetReference_t	  skeletonRef;
	idList<unsigned char> meshBytes;
	idList<unsigned char> skeletonBytes;
	if ( !assets.Find( "models/map_objects/imp_mine/turret_chair.glm", meshRef ) ||
		 !assets.Find( "models/map_objects/imp_mine/turret_chair.gla", skeletonRef ) ||
		 !assets.Read( meshRef, meshBytes, maximumInput ) ||
		 !assets.Read( skeletonRef, skeletonBytes, maximumInput ) ) {
		return false;
	}
	bspSettings_t limits;
	limits.memoryLimit		 = maximumInput * 2;
	limits.maximumReferences = maximumInput;
	glaView_t skeleton;
	glmView_t mesh;
	if ( !skeleton.Open( skeletonBytes.Ptr( ), skeletonBytes.Num( ), limits ) ||
		 !mesh.Open( meshBytes.Ptr( ), meshBytes.Num( ), skeleton, limits ) ) {
		return false;
	}
	char		animation[ 512 ];
	const idStr animationMember = idStr( mesh.AnimationPath( ) ) + ".gla";
	if ( !archiveView_t::Normalize( animationMember.c_str( ), animation ) ||
		 idStr::Icmp( animation, skeletonRef.name ) != 0 ) {
		return false;
	}
	const char *const names[]	= { "*seat", "*flash01", "*flash02" };
	bool			  seen[ 3 ] = { };
	for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
		glmSurface_t surface;
		if ( !mesh.ReadSurface( i, surface ) ) {
			return false;
		}
		for ( int index = 0; index < 3; ++index ) {
			if ( idStr::Icmp( surface.name, names[ index ] ) != 0 ) {
				continue;
			}
			ravenRigidTag_t sourceTag;
			glaBone_t		sourceBone;
			if ( seen[ index ] || !ReadRavenRigidTag( mesh, skeleton, i, sourceTag ) ||
				 !skeleton.ReadBone( sourceTag.bone, sourceBone ) ) {
				common->Warning( "jkxQ3Convert: invalid or duplicate chair tag '%s'", names[ index ] );
				return false;
			}
			mapEmplacedTag_t &tag = tags[ index ];
			idStr::Copynz( tag.bone, sourceBone.name, sizeof( tag.bone ) );
			for ( int axis = 0; axis < 3; ++axis ) {
				if ( !( sourceTag.origin[ axis ] >= -1000000 && sourceTag.origin[ axis ] <= 1000000 ) ) {
					return false;
				}
				tag.offset[ axis ] = float( sourceTag.origin[ axis ] );
				for ( int component = 0; component < 3; ++component ) {
					tag.axis[ axis ][ component ] = float( sourceTag.axis[ axis ][ component ] );
				}
			}
			seen[ index ] = true;
			break;
		}
	}
	for ( int index = 0; index < 3; ++index ) {
		if ( !seen[ index ] ) {
			common->Warning( "jkxQ3Convert: missing chair tag '%s'", names[ index ] );
			return false;
		}
	}
	return true;
}

static bool MapInlinesSourceWorld( idMapFile &map ) {
	const idMapEntity *worldModel = map.FindEntity( "q3_source_world" );
	return worldModel != NULL && worldModel->epairs.GetBool( "inline" );
}

static bool HasCompiledAreaGeometry( const idList<procAreaBounds_t> &bounds ) {
	for ( int i = 0; i < bounds.Num( ); ++i ) {
		if ( bounds[ i ].hasVertices ) {
			return true;
		}
	}
	return false;
}

static bool ResolveKejimBaseDestination( assetSet_t &assets, const char *stem, const bspSettings_t &limits,
										 uint64_t &work, idStr &nextMap, const char *playerDefinition ) {
	if ( !idGameDirPolicy::IsPortableSegment( stem ) || strchr( stem, '.' ) != NULL || strlen( stem ) > 100 ) {
		return false;
	}
	assetReference_t	  reference;
	idList<unsigned char> bytes;
	const uint64_t		  maximumSourceBytes = 32u * 1024u * 1024u;
	const uint64_t sourceLimit = limits.memoryLimit < maximumSourceBytes ? limits.memoryLimit : maximumSourceBytes;
	if ( !assets.Find( "maps/kejim_base.bsp", reference ) || !assets.Read( reference, bytes, sourceLimit ) ||
		 assets.Diagnostic( ).references > work ) {
		return false;
	}
	work -= assets.Diagnostic( ).references;
	unsigned char digest[ idCrypto::SHA256_DIGEST_BYTES ];
	idCrypto::SHA256( bytes.Ptr( ), size_t( bytes.Num( ) ), digest );
	bytes.Clear( );
	char		hash[ sizeof( digest ) * 2 + 1 ];
	const char *digits = "0123456789abcdef";
	for ( int i = 0; i < int( sizeof( digest ) ); ++i ) {
		hash[ i * 2 ]	  = digits[ digest[ i ] >> 4 ];
		hash[ i * 2 + 1 ] = digits[ digest[ i ] & 15 ];
	}
	hash[ sizeof( digest ) * 2 ] = '\0';
	const idStr path			 = outputNamespace.Map( stem );
	idStr		alternateProc	 = path;
	alternateProc.SetFileExtension( MD5R_PROC_FILE_EXT );
	if ( fileSystem->ReadFile( alternateProc, NULL ) >= 0 ||
		 fileSystem->ReadFile( alternateProc + Lexer::sCompiledFileSuffix, NULL ) >= 0 ||
		 fileSystem->ReadFile( path + ".procc", NULL ) >= 0 || fileSystem->ReadFile( path + ".mapc", NULL ) >= 0 ) {
		return false;
	}
	{
		idFileLocal sidecar( fileSystem->OpenFileRead( path + ".entities.json", false ) );
		char		header[ 256 ];
		const int count = static_cast<idFile *>( sidecar ) != NULL ? sidecar->Read( header, sizeof( header ) - 1 ) : 0;
		if ( count <= 0 ) {
			return false;
		}
		header[ count ]		 = '\0';
		const idStr expected = va( "\"sourceBspSha256\":\"%s\"", hash );
		if ( strstr( header, expected.c_str( ) ) == NULL ) {
			return false;
		}
	}
	uint32_t crc;
	bool	 inlineWorld = false;
	{
		const int length = fileSystem->ReadFile( path + ".map", NULL );
		idMapFile map;
		if ( length <= 0 || length > 128 * 1024 * 1024 || uint64_t( length ) > limits.memoryLimit / 4 ||
			 !map.Parse( path.c_str( ), true, false, false ) || map.GetNumEntities( ) <= 0 ||
			 idStr::Icmp( map.GetEntity( 0 )->epairs.GetString( "title" ), "jk2" ) != 0 ||
			 ( playerDefinition != NULL &&
			   idStr::Icmp( map.GetEntity( 0 )->epairs.GetString( "player" ), playerDefinition ) != 0 ) ) {
			return false;
		}
		crc = map.GetGeometryCRC( );
		inlineWorld = MapInlinesSourceWorld( map );
	}
	idFileLocal			 proc( fileSystem->OpenFileRead( path + ".proc", false ) );
	procAreaView_t		 ownership;
	procAreaDiagnostic_t diagnostic;
	bspSettings_t		 procLimits = limits;
	procLimits.maximumReferences	= work;
	idList<procAreaBounds_t> compiledBounds;
	if ( static_cast<idFile *>( proc ) == NULL ||
		 !ReadProcAreas( *proc, crc, procLimits, ownership, diagnostic, inlineWorld ? &compiledBounds : NULL ) ) {
		return false;
	}
	if ( inlineWorld && !HasCompiledAreaGeometry( compiledBounds ) ) {
		common->Warning( "jkxQ3Convert: inline Base destination '%s' has an empty area PROC; recompile the map", stem );
		return false;
	}
	nextMap = idStr( outputNamespace.maps ) + "/" + stem;
	return true;
}

struct kejimBeamTrain_t {
	int			entity;
	int			model;
	const char *alias;
	const char *firstCorner;
	int			speed;
	bool		startOn;
};

static const kejimBeamTrain_t *KejimBeamTrain( int entity ) {
	static const kejimBeamTrain_t trains[] = { { 159, 62, "moving_laser_end1", "pc_laser1", 30, false },
											   { 1221, 185, "moving_laser_end2", "pc_laser4", 30, false },
											   { 1228, 186, "moving_laser_end3", "mle1", 30, false },
											   { 1236, 187, "moving_laser_end4", "zig1", 30, false },
											   { 1242, 188, "moving_laser_end5", "zag1", 30, false },
											   { 1632, 353, "laser_middle_move", "middle_move1", 30, true },
											   { 1633, 354, "laser_middle_move2", "middle_move1", 10, true },
											   { 1635, 355, "laser_middle_move3", "middle_move1", 17, true } };
	for ( int i = 0; i < int( sizeof( trains ) / sizeof( trains[ 0 ] ) ); ++i ) {
		if ( trains[ i ].entity == entity ) {
			return &trains[ i ];
		}
	}
	return NULL;
}

static bool FindBeamTrainCorner( const entityView_t &entities, const char *alias, uint64_t &work, int &corner,
								 bool &hasOutput ) {
	corner	  = -1;
	hasOutput = false;
	for ( int i = 0; i < entities.Count( ); ++i ) {
		const uint64_t charge = uint64_t( entities.Entity( i )->pairCount ) + 1;
		if ( charge > work ) {
			return false;
		}
		work -= charge;
		const entityString_t *name = entities.Find( i, "targetname" );
		if ( name == NULL || !entities.Equal( *name, alias ) ) {
			continue;
		}
		const entityString_t *classname = entities.Find( i, "classname" );
		if ( classname == NULL ) {
			return false;
		}
		if ( entities.Equal( *classname, "path_corner" ) ) {
			if ( corner >= 0 ) {
				return false;
			}
			corner = i;
		} else {
			hasOutput = true;
		}
	}
	return true;
}

static bool ReadKejimBeamTrain( const bspView_t &bsp, const entityView_t &entities, const kejimBeamTrain_t &train,
								float flags, mapScriptRunner_t &runner, uint64_t &work ) {
	char		modelName[ 32 ];
	char		expectedModel[ 32 ];
	char		firstAlias[ 64 ];
	float		speed = 0;
	bool		found;
	bspModel_t	model;
	bspBrush_t	brush;
	bspShader_t shader;
	idStr::snPrintf( expectedModel, sizeof( expectedModel ), "*%d", train.model );
	if ( strcmp( runner.targetName, train.alias ) != 0 || flags != ( train.startOn ? 1 : 0 ) ||
		 !RunnerText( entities, train.entity, "model", modelName, sizeof( modelName ) ) ||
		 strcmp( modelName, expectedModel ) != 0 ||
		 !RunnerText( entities, train.entity, "target", firstAlias, sizeof( firstAlias ) ) ||
		 strcmp( firstAlias, train.firstCorner ) != 0 || !entities.Scalar( train.entity, "speed", speed, found ) ||
		 !found || speed != float( train.speed ) || !bsp.ReadModel( train.model, model ) || model.surfaceCount != 0 ||
		 model.brushCount != 1 || !bsp.ReadBrush( model.firstBrush, brush ) || brush.sideCount != 6 ||
		 !bsp.ReadShader( brush.shader, shader ) || shader.contents != raven::CONTENTS_TRANSLUCENT ||
		 strcmp( shader.name, "textures/system/nodraw" ) != 0 ) {
		return false;
	}
	for ( int i = 0; i < brush.sideCount; ++i ) {
		bspBrushSide_t side;
		if ( !bsp.ReadBrushSide( brush.firstSide + i, side ) || !bsp.ReadShader( side.shader, shader ) ||
			 strcmp( shader.name, "textures/system/nodraw" ) != 0 ) {
			return false;
		}
	}
	int	 corner;
	bool hasOutput;
	if ( !FindBeamTrainCorner( entities, firstAlias, work, corner, hasOutput ) || corner < 0 ) {
		return false;
	}
	int visited[ MAX_KEJIM_BEAM_TRAIN_CORNERS ];
	while ( runner.beamTrainCount < MAX_KEJIM_BEAM_TRAIN_CORNERS ) {
		const int index				= runner.beamTrainCount++;
		visited[ index ]			= corner;
		mapBeamTrainCorner_t &point = runner.beamTrainCorners[ index ];
		char				  next[ 64 ];
		point.speed = speed;
		if ( !entities.Vector( corner, "origin", point.origin, found ) || !found ||
			 !entities.Scalar( corner, "speed", point.speed, found ) || point.speed < 1 || point.speed > 4096 ||
			 entities.Find( corner, "wait" ) != NULL || entities.Find( corner, "spawnflags" ) != NULL ||
			 entities.Find( corner, "linear" ) != NULL ||
			 !RunnerText( entities, corner, "target", next, sizeof( next ) ) ) {
			return false;
		}
		if ( next[ 0 ] == '\0' ) {
			break;
		}
		if ( !FindBeamTrainCorner( entities, next, work, corner, hasOutput ) ) {
			return false;
		}
		if ( corner < 0 ) {
			if ( train.entity != 159 || strcmp( next, "laser_border6" ) != 0 || hasOutput ) {
				return false;
			}
			common->Printf( "jkxQ3Convert: Kejim beam train %d stops before absent '%s'\n", train.entity, next );
			break;
		}
		if ( hasOutput ) {
			idStr::Copynz( point.fire, next, sizeof( point.fire ) );
		}
		if ( corner == visited[ 0 ] ) {
			runner.beamTrainLoop = true;
			break;
		}
		for ( int i = 1; i <= index; ++i ) {
			if ( corner == visited[ i ] ) {
				return false;
			}
		}
		if ( runner.beamTrainCount == MAX_KEJIM_BEAM_TRAIN_CORNERS ) {
			return false;
		}
	}
	runner.beamTrainStartOn = train.startOn;
	return runner.beamTrainCount >= 2;
}

static bool ReadShotSwitch( const bspView_t &bsp, int modelIndex, mapScriptRunner_t &runner ) {
	bspModel_t	model;
	bspBrush_t	brush;
	bspShader_t shader;
	if ( !bsp.ReadModel( modelIndex, model ) || model.surfaceCount != 0 || model.brushCount != 1 ||
		 !bsp.ReadBrush( model.firstBrush, brush ) || brush.sideCount != 6 || !bsp.ReadShader( brush.shader, shader ) ||
		 strcmp( shader.name, "textures/system/shotonlyclip" ) != 0 ||
		 shader.contents != ( raven::CONTENTS_SHOTCLIP | raven::CONTENTS_TRANSLUCENT ) ) {
		return false;
	}
	int faces = 0;
	for ( int i = 0; i < brush.sideCount; ++i ) {
		bspBrushSide_t side;
		bspPlane_t	   plane;
		if ( !bsp.ReadBrushSide( brush.firstSide + i, side ) || side.shader != brush.shader ||
			 !bsp.ReadPlane( side.plane, plane ) ) {
			return false;
		}
		for ( int axis = 0; axis < 3; ++axis ) {
			const float normal = plane.normal[ axis ];
			if ( plane.normal[ ( axis + 1 ) % 3 ] != 0 || plane.normal[ ( axis + 2 ) % 3 ] != 0 ) {
				continue;
			}
			if ( normal == 1 && plane.distance == model.maximum[ axis ] ) {
				faces |= 1 << ( axis * 2 );
			} else if ( normal == -1 && -plane.distance == model.minimum[ axis ] ) {
				faces |= 1 << ( axis * 2 + 1 );
			}
		}
	}
	if ( faces != 63 ) {
		return false;
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( model.minimum[ axis ] >= model.maximum[ axis ] ) {
			return false;
		}
		runner.origin[ axis ]				 = 0.5f * model.minimum[ axis ] + 0.5f * model.maximum[ axis ];
		runner.shotSwitchBounds[ 0 ][ axis ] = model.minimum[ axis ] - runner.origin[ axis ];
		runner.shotSwitchBounds[ 1 ][ axis ] = model.maximum[ axis ] - runner.origin[ axis ];
	}
	return true;
}

static bool BindEncounterActorScript( assetSet_t &assets, const char *path, const char *stem, bool &bound,
									  idList<unsigned char> &bytes, idFile_Memory &translated, uint64_t &work,
									  campaignRunners_t &runners, campaignSoundContext_t *sounds = NULL,
									  bool actorPatrol = false ) {
	if ( bound ) {
		return true;
	}
	assetReference_t	reference;
	icarusView_t		view;
	icarusTranslation_t result = { };
	translated.Clear( false );
	if ( !assets.Find( path, reference ) || !assets.Read( reference, bytes, 4096u ) ||
		 !view.Open( bytes.Ptr( ), bytes.Num( ) ) ||
		 !( actorPatrol ? WriteIcarusActorPatrolScript( view, stem, &translated, result )
						: WriteIcarusScript( view, stem, &translated, result,
											 sounds != NULL ? CollectCampaignSound : NULL, sounds ) ) ) {
		common->Warning( "jkxQ3Convert: cannot translate encounter actor script '%s' (opcode %u at byte %d)", path,
						 result.opcode, result.offset );
		return false;
	}
	const uint64_t scriptWork = uint64_t( bytes.Num( ) ) * 3;
	const int	   length	  = translated.Length( );
	if ( scriptWork > work || length > RUNNER_SCRIPT_LIMIT - runners.script.Length( ) ||
		 runners.script.Write( translated.GetDataPtr( ), length ) != length ) {
		return false;
	}
	work -= scriptWork;
	bound = true;
	return true;
}

// This fallback serves map-authored, target-activated humanoids with native archetypes.
static bool IsPostTriggeredHumanoid( const entityView_t &entities, int index, const entityString_t &target ) {
	return target.length > 0 && entities.Find( index, "NPC_target" ) == NULL &&
		   entities.Find( index, "painScript" ) == NULL && entities.Find( index, "NPC_type" ) == NULL;
}

struct postSquadScript_t {
	const char *source;
	const char *stem;
	bool		navWait;
	bool		aim;
};

static const postSquadScript_t postSquadScripts[] = {
	{ "ambush_officer", "post_squad_ambush_officer", true, false },
	{ "generic_go", "post_squad_go", true, false },
	{ "generic_go_stand", "post_squad_go_stand", true, false },
	{ "generic_go_silent", "post_squad_go_silent", true, false },
	{ "stand_shoot", "post_squad_stand", false, false },
	{ "stand_shoot_silent", "post_squad_stand_silent", false, false },
	{ "stand_shoot_burst_silent", "post_squad_burst", false, true },
	{ "spawn_crouch", "post_squad_crouch", false, false },
	{ "crouch_silent", "post_squad_crouch_silent", false, false },
	{ "st_conv2", "post_squad_conversation", false, false },
};

struct janBoothClip_t {
	const char *clip;
	const char *stem;
};

static const janBoothClip_t janBoothClips[] = {
	{ "BOTH_CONSOLE1", "jan_booth_console" },
	{ "BOTH_TALKGESTURE1", "jan_booth_talk1" },
	{ "BOTH_TALKGESTURE4", "jan_booth_talk4" },
};

struct postDeathDonor_t {
	int			entity;
	float		yaw;
	const char *target;
	const char *alias;
	const char *spawn;
	const char *anger;
	const char *firstGoal;
	const char *secondGoal;
	int			delayMilliseconds;
};

static const postDeathDonor_t *PostDeathDonor( int index ) {
	static const postDeathDonor_t donors[] = {
		{ 348, 360, "", "st_alert1", "2_point_patrol", "", "emplaced_gun2", "investigate_bigdoor", 2000 },
		{ 350, 270, "outside_troops", "imp_alert", "", "anger_inspect", "", "", 0 },
		{ 783, 90, "", "st_alert2", "", "", "", "", 0 },
		{ 784, 135, "", "st_alert3", "2_point_patrol", "attack_kyle", "st_patrol5", "shoot_bigdoor", 2000 },
		{ 790, 45, "outside_troops", "outside", "2_point_patrol", "attack_jan", "st_patrol6", "investigate_bigdoor2",
		  0 },
		{ 801, 180, "outside_troops", "outside", "nearest", "", "", "", 0 },
		{ 857, 45, "outside_troops", "outside", "", "attack_jan", "", "", 0 } };
	for ( int i = 0; i < int( sizeof( donors ) / sizeof( donors[ 0 ] ) ); ++i ) {
		if ( donors[ i ].entity == index ) {
			return &donors[ i ];
		}
	}
	return NULL;
}

static bool MatchPostDeathDonorField( const entityView_t &entities, int index, const char *key, const char *expected,
									  bool script = false ) {
	const entityString_t *field = entities.Find( index, key );
	if ( expected[ 0 ] == '\0' ) {
		return field == NULL;
	}
	if ( field == NULL ) {
		return false;
	}
	const idStr value = script ? idStr( "kejim_post/" ) + expected : idStr( expected );
	return entities.Equal( *field, value.c_str( ) );
}

static bool HaveJanBoothClips( ) {
	if ( fileSystem->ReadFile( "def/jan_booth.def", NULL ) <= 0 ) {
		return false;
	}
	for ( const janBoothClip_t &clip : janBoothClips ) {
		if ( fileSystem->ReadFile( va( "models/jk2/%s.md5anim", clip.stem ), NULL ) <= 0 ) {
			return false;
		}
	}
	return true;
}

struct postCoreTroop_t {
	int			sourceEntity;
	int			flags;
	const char *firstGoal;
	const char *secondGoal;
	int			delayMilliseconds;
};

static const postCoreTroop_t *FindPostCoreTroop( int sourceEntity ) {
	static const postCoreTroop_t troops[] = {
		{ 181, 1, "st_go3", "st_go2", 2000 }, { 308, 0, "catwalk1", NULL, 2500 }, { 846, 768, "st_go2", NULL, 3250 },
		{ 847, 256, "st_go1", NULL, 3250 },	  { 848, 0, "catwalk2", NULL, 2500 }, { 816, 256, "door1", NULL, 0 },
		{ 817, 768, "door2", NULL, 750 },	  { 1686, 0, "door1", NULL, 1500 },
	};
	for ( int i = 0; i < static_cast<int>( sizeof( troops ) / sizeof( troops[ 0 ] ) ); ++i ) {
		if ( troops[ i ].sourceEntity == sourceEntity ) {
			return &troops[ i ];
		}
	}
	return NULL;
}

struct postWalkwayBrush_t {
	int			sourceEntity;
	int			model;
	int			flags;
	int			firstSurface;
	int			surfaceCount;
	int			firstBrush;
	int			brushCount;
	const char *alias;
	bool		replacement;
};

static const postWalkwayBrush_t *PostWalkwayBrush( int sourceEntity, const char *alias, bool usable ) {
	static const postWalkwayBrush_t brushes[] = {
		{ 1782, 413, 0, 14968, 35, 6698, 6, "broken_hall1", true },
		{ 1783, 414, 1, 15003, 14, 6704, 3, "broken_hall1", true },
		{ 1784, 415, 1, 15017, 30, 6707, 4, "broken_hall1", true },
		{ 1785, 416, 1, 15047, 0, 6711, 1, "hall_floor1", false },
		{ 1786, 417, 1, 15047, 18, 6712, 3, "hall_floor1", false },
		{ 1805, 433, 2049, 15191, 18, 6750, 3, "hall_floor2", false },
		{ 1806, 434, 2049, 15209, 18, 6753, 3, "hall_floor3", false },
		{ 1807, 435, 1, 15227, 18, 6756, 3, "hall_floor4", false },
		{ 1809, 436, 1, 15245, 35, 6759, 6, "broken_hall1", true },
	};
	for ( int i = 0; i < static_cast<int>( sizeof( brushes ) / sizeof( brushes[ 0 ] ) ); ++i ) {
		const postWalkwayBrush_t &brush = brushes[ i ];
		if ( brush.sourceEntity == sourceEntity && brush.replacement == usable && strcmp( brush.alias, alias ) == 0 ) {
			return &brush;
		}
	}
	return NULL;
}

struct postFuelPulse_t {
	int			entity;
	int			aimEntity;
	const char *alias;
	const char *aimAlias;
	int			delay;
	int			jitter;
	bool		large;
};

static const postFuelPulse_t *PostFuelPulse( int entity ) {
	static const postFuelPulse_t sources[] = {
		{ 1552, 1553, "fuel_smoke2", "t336", 200, 0, false },
		{ 1554, 1555, "fuel_smoke", "t337", 200, 0, false },
		{ 1696, 1697, "fuel_pipe_fx", "t360", 2500, 750, false },
		{ 1698, 1699, "fuel_pipe_fx", "t361", 3100, 500, false },
		{ 1829, 1828, "broken_pipes_fx", "steam_aim2", 200, 0, true },
		{ 1831, 1830, "broken_pipes_fx", "steam_aim3", 200, 0, true },
	};
	for ( int i = 0; i < static_cast<int>( sizeof( sources ) / sizeof( sources[ 0 ] ) ); ++i ) {
		if ( sources[ i ].entity == entity ) {
			return &sources[ i ];
		}
	}
	return NULL;
}

struct postFuelSmoke_t {
	int			entity;
	int			aimEntity;
	const char *aimAlias;
};

static const postFuelSmoke_t *PostFuelSmoke( int entity ) {
	static const postFuelSmoke_t sources[] = {
		{ 948, 249, "steam_aim" },
		{ 1556, 1557, "t338" },
	};
	for ( const postFuelSmoke_t &source : sources ) {
		if ( entity == source.entity ) {
			return &source;
		}
	}
	return NULL;
}

struct postHallSteam_t {
	int			sourceEntity;
	const char *alias;
	const char *target;
	int			targetEntity;
};

static const postHallSteam_t *PostHallSteam( int index ) {
	static const postHallSteam_t sources[] = {
		{ 1816, "hall_smoke", "t4", 1771 },	   { 1818, "hall_smoke", "t5", 1817 },
		{ 1820, "bhall_smoke", "t371", 1819 }, { 1822, "bhall_smoke", "t372", 1821 },
		{ 1824, "bhall_smoke", "t373", 1823 }, { 1826, "bhall_smoke", "t9", 604 },
	};
	for ( int i = 0; i < static_cast<int>( sizeof( sources ) / sizeof( sources[ 0 ] ) ); ++i ) {
		if ( index == sources[ i ].sourceEntity ) {
			return &sources[ i ];
		}
	}
	return NULL;
}

static const char *const POST_HALL_EXPLOSIONS[] = {
	"effects/jk2/post_hall_huge.fx",
	"effects/jk2/post_hall_small.fx",
	"effects/jk2/post_hall_ion.fx",
};

struct walkwayExplosionSource_t {
	int			entity;
	const char *alias;
	const char *sourceEffect;
	int			nativeEffect;
};

static const walkwayExplosionSource_t *PostWalkwayExplosion( int index ) {
	static const walkwayExplosionSource_t sources[] = {
		{ 1810, "hall_floor2", "env/huge_explosion", 0 },
		{ 1811, "hall2_exp1", "explosion1", 1 },
		{ 1812, "hall2_exp1", "explosion1", 1 },
		{ 1813, "hall2_exp1", "explosion1", 1 },
		{ 1815, "bhall_boom", "env/huge_explosion", 0 },
		{ 811, "generator_explosion1", "env/ion_cannon_explosion", 2 },
		{ 812, "generator_explosion2", "tripmine/explosion", 3 },
		{ 813, "generator_explosion3", "tripmine/explosion", 3 },
		{ 1827, "pipes_explode1", "env/ion_cannon_explosion", 2 },
		{ 1836, "bridge_death_fx1", "env/huge_explosion", 0 },
		{ 1837, "bridge_death_fx2", "env/huge_explosion", 0 },
	};
	for ( const walkwayExplosionSource_t &source : sources ) {
		if ( source.entity == index ) {
			return &source;
		}
	}
	return NULL;
}

struct firstWalkwayCallback_t {
	int			sourceEntity;
	const char *alias;
	const char *path;
	int			length;
	const char *sha256;
};

static const firstWalkwayCallback_t FIRST_WALKWAY_CALLBACKS[] = {
	{ 12, "run_kyle_safe", "scripts/kejim_post/kyle_safe.ibi", 510,
	  "408778219071c07dca4f582262d4608af7bb9b820f3e434e3707c0aa5b85d2cc" },
	{ 315, "run_explosion_timer", "scripts/kejim_post/walkway_explosion.ibi", 1006,
	  "3525cd6ecd1a33ab2f121aeda59b62697662cf18b57f26351e016796ef931680" },
	{ 1789, "run_hall_fall", "scripts/kejim_post/hall_fall.ibi", 3606,
	  "85cfdd45e0ce8479b0388ad34aa78819d346c485e71b8118229eb24df8757cb8" },
};

static const firstWalkwayCallback_t *FirstWalkwayCallback( int index ) {
	for ( const firstWalkwayCallback_t &callback : FIRST_WALKWAY_CALLBACKS ) {
		if ( index == callback.sourceEntity ) {
			return &callback;
		}
	}
	return NULL;
}

static bool FirstWalkwayCallbackIdentity( const firstWalkwayCallback_t &callback, const idList<unsigned char> &bytes ) {
	if ( bytes.Num( ) != callback.length ) {
		return false;
	}
	unsigned char digest[ idCrypto::SHA256_DIGEST_BYTES ];
	idCrypto::SHA256( bytes.Ptr( ), size_t( bytes.Num( ) ), digest );
	const char *hex = "0123456789abcdef";
	for ( int i = 0; i < int( sizeof( digest ) ); ++i ) {
		if ( hex[ digest[ i ] >> 4 ] != callback.sha256[ i * 2 ] ||
			 hex[ digest[ i ] & 15 ] != callback.sha256[ i * 2 + 1 ] ) {
			return false;
		}
	}
	return true;
}

static const mapScriptRunner_t *FirstWalkwayReceiver( const campaignRunners_t &runners, int sourceEntity,
													  const char *alias ) {
	for ( int i = 0; i < runners.entries.Num( ); ++i ) {
		const mapScriptRunner_t &entry = runners.entries[ i ];
		if ( entry.sourceEntity == sourceEntity &&
			 ( strcmp( entry.targetName, alias ) == 0 || strcmp( entry.scriptTargetName, alias ) == 0 ||
			   ( entry.triggerModel > 0 && strcmp( entry.relayTarget, alias ) == 0 ) ) ) {
			return &entry;
		}
	}
	return NULL;
}

static bool CheckFirstWalkwayClosure( const entityView_t &entities, const campaignRunners_t &runners ) {
	bool complete = true;
	// Retail #315's byte 524 uses the singular alias. The real jets were activated by the plural alias at byte 91.
	// Keep that unmatched source USE explicit and never synthesize a receiver for it.
	for ( int i = 0; i < entities.Count( ); ++i ) {
		const char *const aliasKeys[] = { "targetname", "script_targetname", "NPC_targetname" };
		for ( const char *key : aliasKeys ) {
			const entityString_t *alias = entities.Find( i, key );
			if ( alias != NULL && entities.Equal( *alias, "broken_pipe_fx" ) ) {
				common->Warning( "jkxQ3Convert: expected #315 USE at byte 524 to have no retail receiver (found %d)",
								 i );
				return false;
			}
		}
	}
	for ( const firstWalkwayCallback_t &callback : FIRST_WALKWAY_CALLBACKS ) {
		const mapScriptRunner_t *entry = FirstWalkwayReceiver( runners, callback.sourceEntity, callback.alias );
		if ( entry == NULL || strcmp( entry->sourceScript, callback.path ) != 0 ) {
			common->Warning( "jkxQ3Convert: first walkway missing runner %d '%s'", callback.sourceEntity,
							 callback.alias );
			complete = false;
		}
	}

	struct requiredWalkwayReceiver_t {
		int			sourceEntity;
		const char *alias;
	};

	static const requiredWalkwayReceiver_t required[] = {
		{ 13, "broken_pipes" },		  { 14, "broken_pipes" },
		{ 15, "broken_pipes" },		  { 18, "run_hall_fall" },
		{ 19, "ww_death" },			  { 33, "ww_death" },
		{ 306, "spawn_squad14" },	  { 316, "run_explosion_timer" },
		{ 855, "ww1_troop1" },		  { 1552, "fuel_smoke2" },
		{ 1696, "fuel_pipe_fx" },	  { 1698, "fuel_pipe_fx" },
		{ 1770, "hall_trail" },		  { 1779, "sound1" },
		{ 1780, "hall2_chunk1" },	  { 1781, "hall2b" },
		{ 1782, "broken_hall1" },	  { 1783, "broken_hall1" },
		{ 1784, "broken_hall1" },	  { 1785, "hall_floor1" },
		{ 1786, "hall_floor1" },	  { 1788, "hall_fall_cam1" },
		{ 1805, "hall_floor2" },	  { 1806, "hall_floor3" },
		{ 1807, "hall_floor4" },	  { 1809, "broken_hall1" },
		{ 1810, "hall_floor2" },	  { 1811, "hall2_exp1" },
		{ 1812, "hall2_exp1" },		  { 1813, "hall2_exp1" },
		{ 1815, "bhall_boom" },		  { 1816, "hall_smoke" },
		{ 1818, "hall_smoke" },		  { 1827, "pipes_explode1" },
		{ 1829, "broken_pipes_fx" },  { 1831, "broken_pipes_fx" },
		{ 1832, "ww_fake_kyle" },	  { 1836, "bridge_death_fx1" },
		{ 1837, "bridge_death_fx2" },
	};
	for ( const requiredWalkwayReceiver_t &expected : required ) {
		if ( FirstWalkwayReceiver( runners, expected.sourceEntity, expected.alias ) == NULL ) {
			common->Warning( "jkxQ3Convert: first walkway missing receiver %d '%s'", expected.sourceEntity,
							 expected.alias );
			complete = false;
		}
	}
	for ( const hallRoffBinding_t &binding : HALL_ROFF_BINDINGS ) {
		if ( binding.frameCount != 160 ) {
			continue;
		}
		const mapScriptRunner_t *mover = FirstWalkwayReceiver( runners, binding.sourceEntity, binding.alias );
		if ( mover == NULL || !mover->scriptedMover || mover->usableModel != binding.model ||
			 mover->scriptedRoffs.Num( ) != 1 || mover->scriptedRoffs[ 0 ].frameCount != binding.frameCount ) {
			common->Warning( "jkxQ3Convert: first walkway missing exact motion %d '%s'", binding.sourceEntity,
							 binding.alias );
			complete = false;
		}
	}
	const mapScriptRunner_t *trigger  = FirstWalkwayReceiver( runners, 18, "run_hall_fall" );
	const mapScriptRunner_t *timer	  = FirstWalkwayReceiver( runners, 316, "run_explosion_timer" );
	const mapScriptRunner_t *camera	  = FirstWalkwayReceiver( runners, 1788, "hall_fall_cam1" );
	const mapScriptRunner_t *hall2b	  = FirstWalkwayReceiver( runners, 1781, "hall2b" );
	const mapScriptRunner_t *pipeClip = FirstWalkwayReceiver( runners, 13, "broken_pipes" );
	const mapScriptRunner_t *pipeJet  = FirstWalkwayReceiver( runners, 1552, "fuel_smoke2" );
	const mapScriptRunner_t *trail	  = FirstWalkwayReceiver( runners, 1770, "hall_trail" );
	if ( trigger == NULL || trigger->triggerModel != 8 || trigger->inactive || trigger->wait != -1 ||
		 trigger->triggerUse || trigger->triggerFacing || trigger->triggerNPCOnly || trigger->triggerAnyActor ||
		 timer == NULL || timer->triggerModel != 135 || timer->inactive || timer->wait != -1 || timer->triggerUse ||
		 timer->triggerFacing || timer->triggerNPCOnly || timer->triggerAnyActor || camera == NULL ||
		 !camera->referenceTag || !camera->cameraTag || hall2b == NULL || !hall2b->walkwayRoffBreak ||
		 hall2b->scriptedRoffs.Num( ) != 1 || hall2b->scriptedRoffs[ 0 ].frameCount != 60 || pipeClip == NULL ||
		 pipeClip->toggleActorClipModel != 5 || pipeJet == NULL || pipeJet->fuelPulseDelay != 200 ||
		 pipeJet->fuelSmoke || trail == NULL || !trail->walkwayTrail || trail->walkwayTrailEffect == NULL ) {
		common->Warning( "jkxQ3Convert: first walkway is missing a touch, camera, joined breakage or timer contract" );
		return false;
	}
	return complete;
}

class sourceTargetIndex_t {
public:
	explicit sourceTargetIndex_t( const entityView_t &source )
		: entities( source ), targets( DEFAULT_HASH_SIZE, source.Count( ) ) {
	}

	bool Build( uint64_t &memory, uint64_t &work ) {
		const uint64_t capacity = sizeof( int ) * ( uint64_t( DEFAULT_HASH_SIZE ) + entities.Count( ) );
		if ( capacity > memory ) {
			return false;
		}
		for ( int index = 0; index < entities.Count( ); ++index ) {
			const uint64_t cost = uint64_t( entities.Entity( index )->pairCount ) + 1;
			if ( cost > work ) {
				return false;
			}
			work -= cost;
			const entityString_t *name = entities.Find( index, "targetname" );
			char				  alias[ 128 ];
			if ( name != NULL && name->length < sizeof( alias ) &&
				 entities.CopyString( *name, alias, sizeof( alias ) ) ) {
				targets.Add( targets.GenerateKey( alias, false ), index );
			}
		}
		memory -= targets.Allocated( );
		return true;
	}

	bool FindUnique( const char *alias, uint64_t &work, int &match ) const {
		match = -1;
		for ( int index = targets.First( targets.GenerateKey( alias, false ) ); index >= 0;
			  index		= targets.Next( index ) ) {
			const uint64_t cost = uint64_t( entities.Entity( index )->pairCount ) + 1;
			if ( cost > work ) {
				return false;
			}
			work -= cost;
			const entityString_t *name = entities.Find( index, "targetname" );
			if ( name != NULL && entities.Equal( *name, alias ) ) {
				if ( match >= 0 ) {
					return false;
				}
				match = index;
			}
		}
		return match >= 0;
	}

private:
	const entityView_t &entities;
	idHashIndex			targets;
};

static bool IsBrushlessForceField( const bspView_t &bsp, const bspModel_t &model ) {
	if ( model.brushCount != 0 || model.surfaceCount <= 0 || model.surfaceCount > 16 ) {
		return false;
	}
	for ( int i = 0; i < model.surfaceCount; ++i ) {
		bspSurface_t surface;
		bspShader_t	 shader;
		if ( !bsp.ReadSurface( model.firstSurface + i, surface ) || !bsp.ReadShader( surface.shader, shader ) ||
			 ( shader.surfaceFlags & raven::SURF_FORCEFIELD ) == 0 ) {
			return false;
		}
	}
	return true;
}

static bool ReadSourceEffectAim( const entityView_t &entities, const sourceTargetIndex_t &targets, int source,
								 uint64_t &work, const float origin[ 3 ], float targetOrigin[ 3 ], idVec3 &direction ) {
	char targetName[ 128 ];
	int	 target;
	bool found;
	if ( !RunnerText( entities, source, "target", targetName, sizeof( targetName ) ) || targetName[ 0 ] == '\0' ||
		 !targets.FindUnique( targetName, work, target ) || !entities.Vector( target, "origin", targetOrigin, found ) ||
		 !found ) {
		return false;
	}
	direction.Set( targetOrigin[ 0 ] - origin[ 0 ], targetOrigin[ 1 ] - origin[ 1 ], targetOrigin[ 2 ] - origin[ 2 ] );
	const float length = direction.Normalize( );
	return length > 0.0f && bspView_t::FloatIsFinite( length );
}

static bool ReadBaseMouseZapTargets( const entityView_t &entities, uint64_t &work,
									 idList<const char *> &absentTargets ) {
	int receivers = 0;
	for ( int i = 0; i < entities.Count( ); ++i ) {
		const uint64_t cost = uint64_t( entities.Entity( i )->pairCount ) * 2 + 1;
		if ( cost > work ) {
			return false;
		}
		work -= cost;
		const entityString_t *target = entities.Find( i, "targetname" );
		if ( target == NULL ) {
			continue;
		}
		if ( entities.Equal( *target, "mousebolton" ) || entities.Equal( *target, "mouseboltoff" ) ) {
			// The retail script issues these calls, but the original map supplies no receivers.
			return false;
		}
		if ( entities.Equal( *target, "mousebolt" ) ) {
			const entityString_t *classname = entities.Find( i, "classname" );
			if ( classname == NULL || !entities.Equal( *classname, "fx_runner" ) ) {
				return false;
			}
			++receivers;
		}
	}
	absentTargets.Append( "mousebolton" );
	absentTargets.Append( "mouseboltoff" );
	return receivers == 8;
}

static bool ReadSecurityAimPath( const entityView_t &entities, int source, uint64_t &work, mapScriptRunner_t &train ) {
	float flags	 = 0;
	float linear = 0;
	float speed	 = 100; // Raven SP_func_train default.
	bool  found;
	char  next[ 128 ];
	if ( !entities.Vector( source, "origin", train.origin, found ) || !found ||
		 !entities.Scalar( source, "spawnflags", flags, found ) || flags != 1 ||
		 !entities.Scalar( source, "linear", linear, found ) || linear != 1 ||
		 !entities.Scalar( source, "speed", speed, found ) || speed < 1 || speed > 4096 ||
		 !RunnerText( entities, source, "target", next, sizeof( next ) ) ) {
		return false;
	}
	train.sourceEntity	   = source;
	train.beamTrainStartOn = true;
	train.linearAimTrain   = true;
	int visited[ MAX_KEJIM_BEAM_TRAIN_CORNERS ];
	for ( int i = 0; i < MAX_KEJIM_BEAM_TRAIN_CORNERS; ++i ) {
		int	 corner;
		bool hasOutput;
		if ( next[ 0 ] == '\0' || !FindBeamTrainCorner( entities, next, work, corner, hasOutput ) || corner < 0 ||
			 hasOutput ) {
			return false;
		}
		for ( int j = 0; j < i; ++j ) {
			if ( corner == visited[ j ] ) {
				train.beamTrainLoop = j == 0 && i >= 2;
				return train.beamTrainLoop;
			}
		}
		visited[ i ]				= corner;
		mapBeamTrainCorner_t &point = train.beamTrainCorners[ i ];
		point.speed					= speed;
		if ( !entities.Vector( corner, "origin", point.origin, found ) || !found ||
			 !entities.Scalar( corner, "speed", point.speed, found ) || point.speed < 1 || point.speed > 4096 ||
			 entities.Find( corner, "wait" ) != NULL || entities.Find( corner, "spawnflags" ) != NULL ||
			 !RunnerText( entities, corner, "target", next, sizeof( next ) ) ) {
			return false;
		}
		++train.beamTrainCount;
	}
	return false;
}

static bool ReadSecurityCamera( const entityView_t &entities, const sourceTargetIndex_t &targets, int source, int flags,
								uint64_t &work, mapScriptRunner_t &camera, campaignRunners_t &runners ) {
	float wait = 0.5f;
	bool  found;
	char  aimAlias[ 128 ];
	char  cycleAlias[ 128 ];
	int	  aim;
	if ( ( flags & ~1 ) != 0 || entities.Find( source, "origin" ) == NULL ||
		 !entities.Scalar( source, "angle", camera.securityBaseYaw, found ) ||
		 !entities.Scalar( source, "wait", wait, found ) || wait < 0 || wait > 60 ||
		 !RunnerText( entities, source, "target", aimAlias, sizeof( aimAlias ) ) || aimAlias[ 0 ] == '\0' ||
		 !targets.FindUnique( aimAlias, work, aim ) ||
		 !RunnerText( entities, source, "target2", cycleAlias, sizeof( cycleAlias ) ) ) {
		return false;
	}
	camera.securityNextEntity = -1;
	if ( cycleAlias[ 0 ] != '\0' ) {
		if ( idStr::Icmpn( cycleAlias, "sec_cam", 7 ) != 0 ||
			 !targets.FindUnique( cycleAlias, work, camera.securityNextEntity ) ) {
			return false;
		}
		const entityString_t *type = entities.Find( camera.securityNextEntity, "classname" );
		if ( type == NULL || !entities.Equal( *type, "misc_camera" ) ) {
			return false;
		}
	}
	const char *const outputs[] = { "target3", "target4", "closetarget" };
	for ( int i = 0; i < 3; ++i ) {
		if ( !RunnerText( entities, source, outputs[ i ], camera.securityOutput[ i ],
						  sizeof( camera.securityOutput[ i ] ) ) ) {
			return false;
		}
	}
	const entityString_t *aimClass = entities.Find( aim, "classname" );
	float				  look[ 3 ];
	if ( aimClass == NULL || !entities.Vector( aim, "origin", look, found ) || !found ) {
		return false;
	}
	if ( entities.Equal( *aimClass, "func_train" ) ) {
		mapScriptRunner_t train = { };
		if ( !ReadSecurityAimPath( entities, aim, work, train ) ) {
			return false;
		}
		idStr::Copynz( train.targetName, aimAlias, sizeof( train.targetName ) );
		idStr::Copynz( camera.securityAim, aimAlias, sizeof( camera.securityAim ) );
		runners.entries.Append( train );
	} else if ( !entities.Equal( *aimClass, "info_null" ) ) {
		return false;
	}
	const idVec3 direction( look[ 0 ] - camera.origin[ 0 ], look[ 1 ] - camera.origin[ 1 ],
							look[ 2 ] - camera.origin[ 2 ] );
	if ( direction.LengthSqr( ) < 0.000001f ) {
		return false;
	}
	const idMat3 axis = direction.ToAngles( ).ToMat3( );
	for ( int i = 0; i < 9; ++i ) {
		camera.securityAxis[ i ] = axis[ i / 3 ][ i % 3 ];
	}
	camera.securityFlags  = flags;
	camera.securityWaitMs = int( wait * 1000.0f + 0.5f );
	camera.securityCamera = true;
	return true;
}

// Raven JK2 misc_model_breakable_init: only inert SOLID-bit placements
// use this path. Animated, targeted and damageable props remain separate.
static bool SimplePlacedModel( const entityView_t &entities, int index ) {
	const char *const keys[] = { "classname",  "model",			 "origin",	   "angle", "angles",
								 "modelscale", "modelscale_vec", "spawnflags", "mins",	"maxs" };
	int				  fields = 0;
	for ( const char *key : keys ) {
		fields += entities.Find( index, key ) != NULL;
	}
	return fields == entities.Entity( index )->pairCount;
}

static bool ReadPlacedModel( const entityView_t &entities, int index, bool scenery, int flags,
							 mapScriptRunner_t &runner ) {
	char model[ 512 ];
	char normalized[ 512 ];
	bool found;
	if ( !RunnerText( entities, index, "model", model, sizeof( model ) ) ||
		 !archiveView_t::Normalize( model, normalized ) || idStr::Cmpn( normalized, "models/", 7 ) != 0 ||
		 !idStr::CheckExtension( normalized, ".md3" ) || strlen( normalized ) >= sizeof( runner.placedSource ) ||
		 idStr::Icmp( normalized, "models/map_objects/ships/tie_fighter.md3" ) == 0 ||
		 entities.Find( index, "origin" ) == NULL || !entities.Vector( index, "angles", runner.placedAngles, found ) ||
		 ( !found && !entities.Scalar( index, "angle", runner.placedAngles[ 1 ], found ) ) ) {
		return false;
	}
	float uniform			= 0;
	runner.placedScale[ 0 ] = 1;
	runner.placedScale[ 1 ] = 1;
	runner.placedScale[ 2 ] = 1;
	if ( !entities.Vector( index, "modelscale_vec", runner.placedScale, found ) ||
		 !entities.Scalar( index, "modelscale", uniform, found ) ) {
		return false;
	}
	runner.placedSolid = !scenery && ( flags & 1 ) != 0;
	for ( int end = 0; runner.placedSolid && end < 2; ++end ) {
		float *bounds = runner.placedBounds[ end ];
		if ( !entities.Vector( index, end == 0 ? "mins" : "maxs", bounds, found ) ) {
			return false;
		}
		if ( !found || ( bounds[ 0 ] == 0 && bounds[ 1 ] == 0 && bounds[ 2 ] == 0 ) ) {
			const float fallback = end == 0 ? -16.0f : 16.0f;
			bounds[ 0 ]			 = fallback;
			bounds[ 1 ]			 = fallback;
			bounds[ 2 ]			 = fallback;
		}
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( uniform != 0 ) {
			runner.placedScale[ axis ] = uniform;
		}
		if ( !( runner.placedScale[ axis ] > 0 && runner.placedScale[ axis ] <= 1024 ) ||
			 idMath::Fabs( runner.placedAngles[ axis ] ) > 36000 ||
			 ( runner.placedSolid &&
			   ( runner.placedBounds[ 0 ][ axis ] >= runner.placedBounds[ 1 ][ axis ] ||
				 runner.placedBounds[ 0 ][ axis ] < -8192 || runner.placedBounds[ 1 ][ axis ] > 8192 ) ) ) {
			return false;
		}
	}
	idStr::Copynz( runner.placedSource, normalized, sizeof( runner.placedSource ) );
	runner.placedScenery = scenery;
	return true;
}

static bool PrepareRack( const entityView_t &entities, int index, bool gun, int flags, mapScriptRunner_t &runner ) {
	const int	skillMask = 256 | 512 | 1024;
	const int	supported = skillMask | ( gun ? 1 : ( 1 | 16 | 64 ) );
	const char *model = gun ? "models/map_objects/kejim/weaponsrack.md3" : "models/map_objects/kejim/weaponsrung.md3";
	if ( ( flags & ~supported ) != 0 || !SimplePlacedModel( entities, index ) ||
		 !ReadPlacedModel( entities, index, false, 1, runner ) || idStr::Icmp( runner.placedSource, model ) != 0 ) {
		return false;
	}
	runner.rackKind		  = gun ? MAP_RACK_GUN : MAP_RACK_AMMO;
	runner.rackFlags	  = flags;
	runner.excludedSkills = ( flags & skillMask ) >> 8;
	const idAngles angles( runner.placedAngles[ 0 ], runner.placedAngles[ 1 ], runner.placedAngles[ 2 ] );
	const idVec3   right = -angles.ToMat3( )[ 1 ];
	const idVec3   origin( runner.origin[ 0 ], runner.origin[ 1 ], runner.origin[ 2 ] );
	for ( int slot = 0; slot < 4; ++slot ) {
		const bool	 health		= slot == 3;
		const float	 side		= health ? 6.0f : float( slot - 1 ) * ( gun ? 9.0f : 8.0f );
		const float	 height		= health ? 24.0f : ( gun ? 23.0f : 7.0f );
		const idVec3 itemOrigin = origin + right * side + idVec3( 0, 0, height );
		idAngles	 itemAngles = angles;
		itemAngles.yaw += gun ? 180.0f : 90.0f;
		if ( gun ) {
			itemAngles.pitch -= 75.0f;
		}
		const idMat3 axis = itemAngles.ToMat3( );
		memcpy( runner.rackSlots[ slot ].origin, itemOrigin.ToFloatPtr( ), sizeof( runner.rackSlots[ slot ].origin ) );
		memcpy( runner.rackSlots[ slot ].axis, axis.ToFloatPtr( ), sizeof( runner.rackSlots[ slot ].axis ) );
	}
	return true;
}

static bool IsConsoleDigit( const char *target ) {
	return strlen( target ) == 8 && strchr( "rgb", target[ 0 ] ) != NULL && target[ 1 ] >= '1' && target[ 1 ] <= '3' &&
		   strcmp( target + 2, "_panel" ) == 0;
}

static bool IsConsoleSymbolOverlay( const char *target ) {
	const char *const colors[] = { "red", "green", "blue" };
	for ( const char *color : colors ) {
		const int length = strlen( color );
		if ( idStr::Cmpn( target, color, length ) == 0 ) {
			const char *suffix = target + length;
			return strcmp( suffix, "_codeset1" ) == 0 || strcmp( suffix, "_codeset2" ) == 0 ||
				   strcmp( suffix, "_codeset3" ) == 0;
		}
	}
	return false;
}

static bool ValidateBaseExaminerBindings( const campaignRunners_t &runners, uint64_t &work ) {
	int callbackCount		 = 0;
	int triggerCount		 = 0;
	int doorCount			 = 0;
	int doorBrushCount		 = 0;
	int hiddenDoorBrushCount = 0;
	int floorCount[ 4 ]		 = { };
	int examinerCount[ 4 ]	 = { };
	int tagCount[ 4 ]		 = { };
	for ( int i = 0; i < runners.entries.Num( ); ++i ) {
		if ( work == 0 ) {
			return false;
		}
		--work;
		const mapScriptRunner_t &entry = runners.entries[ i ];
		if ( strcmp( entry.targetName, "bed_raiser" ) == 0 &&
			 strcmp( entry.sourceScript, "scripts/kejim_base/bed_raise.ibi" ) == 0 ) {
			++callbackCount;
		}
		if ( entry.triggerModel > 0 && entry.triggerUse && entry.triggerFacing &&
			 strcmp( entry.relayTarget, "bed_raiser" ) == 0 ) {
			++triggerCount;
		}
		if ( strcmp( entry.targetName, "bed_door" ) == 0 && entry.usableModel > 0 ) {
			if ( entry.slidingDoor && entry.doorToggle ) {
				++doorCount;
			} else if ( entry.shaderFrames ) {
				++doorBrushCount;
				hiddenDoorBrushCount += int( entry.inactive );
			}
		}
		for ( int bed = 0; bed < 4; ++bed ) {
			char alias[ 16 ];
			if ( entry.scriptedMover && entry.usableModel > 0 ) {
				idStr::snPrintf( alias, sizeof( alias ), "bed%d", bed + 1 );
				floorCount[ bed ] += int( strcmp( entry.scriptTargetName, alias ) == 0 );
				idStr::snPrintf( alias, sizeof( alias ), "bed%d_model", bed + 1 );
				examinerCount[ bed ] +=
					int( strcmp( entry.scriptTargetName, alias ) == 0 && entry.placedSource[ 0 ] != '\0' );
			}
			if ( entry.referenceTag ) {
				idStr::snPrintf( alias, sizeof( alias ), "bed%d_ref", bed + 1 );
				tagCount[ bed ] += int( strcmp( entry.targetName, alias ) == 0 );
			}
		}
	}
	for ( int bed = 0; bed < 4; ++bed ) {
		if ( floorCount[ bed ] != 1 || examinerCount[ bed ] != 1 || tagCount[ bed ] != 1 ) {
			common->Warning( "jkxQ3Convert: Base examiner station %d has an incomplete mover or ref-tag binding",
							 bed + 1 );
			return false;
		}
	}
	if ( callbackCount != 1 || triggerCount != 1 || doorCount != 4 || doorBrushCount != 2 ||
		 hiddenDoorBrushCount != 1 ) {
		common->Warning( "jkxQ3Convert: Base examiner sequence has an incomplete trigger, runner or door binding" );
		return false;
	}
	return true;
}

static bool PrepareCampaignRunners( const bspView_t &bsp, assetSet_t &assets, uint64_t available, uint64_t &work,
									const char *sceneStem, const char *baseExitStem, campaignRunners_t &runners ) {
	entitySettings_t settings;
	settings.limits.memoryLimit		  = size_t( available );
	settings.limits.maximumReferences = work;
	entityView_t entities;
	if ( !entities.Open( bsp, settings ) ) {
		return false;
	}
	work -= entities.Diagnostic( ).references;
	sourceTargetIndex_t sourceTargets( entities );
	if ( !sourceTargets.Build( available, work ) ) {
		return false;
	}
	const bool			  firstWalkwayPost = IsKejimPostExit( entities );
	const entityString_t *baseExitClass	   = entities.Find( 232, "classname" );
	const entityString_t *baseExitAlias	   = entities.Find( 232, "targetname" );
	const entityString_t *baseExitMap	   = entities.Find( 232, "mapname" );
	const bool			  kejimTurretMap =
		firstWalkwayPost || ( baseExitClass != NULL && entities.Equal( *baseExitClass, "target_level_change" ) &&
							  baseExitAlias != NULL && entities.Equal( *baseExitAlias, "endlevel" ) &&
							  baseExitMap != NULL && entities.Equal( *baseExitMap, "artus_mine" ) );
	idList<unsigned char> bytes;
	doorSoundLibrary_t	  doorSounds;
	bool				  checkedDoorSounds = false;
	idFile_Memory		  translated;
	int					  deferred	 = 0;
	int					  candidates = 0;
	int					  relayCount	 = 0;
	int					  triggerCount	 = 0;
	int					  deferredRelays = 0;
	int					  usableCount	 = 0;
	int					  dangerBlockCount		 = 0;
	int					  coolantDoorCount		 = 0;
	int					  podDoorCount			 = 0;
	bool				  boundDangerBlockScript = false;
	int					  mouseSpawnerCount		 = 0;
	int					  fixedBeamCount		 = 0;
	int					  tubeEffectCount				  = 0;
	int					  coolantSteamCount				  = 0;
	int					  hallSteamCount				  = 0;
	int					  beamTrainCount		 = 0;
	int					  movingBeamCount		 = 0;
	int					  janCount		 = 0;
	bool				  boundJanBusy					  = false;
	int					  cinematicActorCount	 = 0;
	int					  shuttleGuardCount		 = 0;
	int					  baseAmbushGuardCount	 = 0;
	int					  crystalGuardCount		 = 0;
	bool				  encounterActorScriptsBound[ 7 ] = { };
	int					  turretRunnerCount			= 0;
	int					  sentryCount				= 0;
	int					  fieldRunnerCount		  = 0;
	int					  podGuardCount			  = 0;
	int					  elevatorGuardCount			  = 0;
	int					  coolantGuardCount				  = 0;
	int					  cutterGuardCount				  = 0;
	int					  baseSecurityCount		 = 0;
	int					  shieldPickupCount				  = 0;
	int					  bactaPickupCount				  = 0;
	int					  securityCount					  = 0;
	const bool haveSecurityBundle = fileSystem->ReadFile( "def/security_cameras.def", NULL ) > 0 &&
									fileSystem->ReadFile( "sound/security_cameras.sndshd", NULL ) > 0 &&
									fileSystem->ReadFile( "models/jk2/security_camera_head.lwo", NULL ) > 0 &&
									fileSystem->ReadFile( "models/jk2/security_camera_base.lwo", NULL ) > 0;
	int					  floorStationCount				  = 0;
	const bool			  haveCargoBundle =
		fileSystem->ReadFile( "def/cargo.def", NULL ) > 0 && fileSystem->ReadFile( "def/rack_items.def", NULL ) > 0 &&
		fileSystem->ReadFile( "def/bacta.def", NULL ) > 0 && fileSystem->ReadFile( "def/shield_pickups.def", NULL ) > 0;
	const bool			  haveRackBundle	= fileSystem->ReadFile( "def/rack_items.def", NULL ) > 0 &&
											  fileSystem->ReadFile( "def/e11_player.def", NULL ) > 0;
	const bool			  haveFloorStations = fileSystem->ReadFile( "def/floor_stations.def", NULL ) > 0 &&
											  fileSystem->ReadFile( "sound/floor_stations.sndshd", NULL ) > 0 &&
											  fileSystem->ReadFile( "models/jk2/floor_station_shield.lwo", NULL ) > 0 &&
											  fileSystem->ReadFile( "models/jk2/floor_station_ammo.lwo", NULL ) > 0;
	const bool			  haveBactaBundle	= fileSystem->ReadFile( "def/bacta.def", NULL ) > 0;
	const bool			  haveShieldBundle	= fileSystem->ReadFile( "def/shield_pickups.def", NULL ) > 0;
	const bool			  haveLooseBattery	= fileSystem->ReadFile( "def/cargo.def", NULL ) > 0 &&
											  fileSystem->ReadFile( "models/jk2/cargo_battery.lwo", NULL ) > 0;
	const bool			  haveLooseBlasterAmmo		  = fileSystem->ReadFile( "def/rack_items.def", NULL ) > 0 &&
														fileSystem->ReadFile( "models/jk2/rack_energy.lwo", NULL ) > 0;
	int		   loosePickupCount			   = 0;
	bool				  haveBaseTripMine		 = false;
	bool				  checkedGuardAssets	 = false;
	bool				  haveGuardAssets		 = false;
	int					  cockpitSpeakerCount	 = 0;
	int					  cinematicAudioCount	 = 0;
	bool				  checkedCinematicActors = false;
	bool				  haveCinematicActors	 = false;
	int					  navGoalCount	 = 0;
	int					  combatPointCount				  = 0;
	bool				  checkedEmplacedTags = false;
	bool				  haveEmplacedTags	  = false;
	mapEmplacedTag_t	  emplacedTags[ 3 ];
	const char *const	  encounterActorPaths[] = {
		"scripts/kejim_base/stand_shoot.ibi",  "scripts/common/standnoshoot.ibi",
		"scripts/common/runnoshoot_guard.ibi", "scripts/kejim_base/nav_turret_death.ibi",
		"scripts/common/crouchshoot.ibi",	   "scripts/common/standshootnoflee.ibi",
		"scripts/common/madatkyle.ibi" };
	const char *const encounterActorStems[] = {
		"base_field_stand_shoot", "base_field_stand_no_shoot", "base_field_run",	 "base_pod_turret_run",
		"base_catwalk_crouch",	  "base_catwalk_stand",		   "base_catwalk_attack" };
	const int standNoFleeScript = 5;
	const int attackKyleScript = 6;
	bool	  probePatrolBound	   = false;
	bool	  warehouseAngerBound = false;
	bool	  generatorAngerBound  = false;
	bool	  upperGuardBound	  = false;
	bool	  postSquadBound[ sizeof( postSquadScripts ) / sizeof( postSquadScripts[ 0 ] ) ] = { };
	bool	  postCoreOfficerBound = false;
	bool	  postCoreTrooperBound = false;
	bool	  postAlarmPatrolBound	   = false;
	bool	  postAlarmConsoleBound	   = false;
	bool	  postAlarmGuardAngerBound = false;
	bool	  towerOfficerBound	   = false;
	bool	  towerTrooperBound	   = false;
	bool	  boothPatrolBound	  = false;
	bool	  rescueAttackBound	  = false;
	bool	  rescueIgnoreBound	  = false;
	bool	  boothOfficerBound	  = false;
	bool	  boothAngerBound	  = false;
	bool	  donorPatrolBound	   = false;
	bool	  donorNearestBound	   = false;
	bool	  donorInspectBound	   = false;
	bool	  donorAttackKyleBound = false;
	bool	  donorAttackJanBound  = false;
	for ( int index = 0; index < entities.Count( ); ++index ) {
		const uint64_t lookup = uint64_t( entities.Entity( index )->pairCount ) * 10 + 1;
		if ( lookup > work ) {
			return false;
		}
		work -= lookup;
		const entityString_t *classname = entities.Find( index, "classname" );
		if ( classname != NULL && entities.Equal( *classname, "point_combat" ) ) {
			mapScriptRunner_t marker = { };
			bool			  found;
			float			  flags = 0.0f;
			if ( ++combatPointCount > COMBAT_POINT_LIMIT || !entities.Vector( index, "origin", marker.origin, found ) ||
				 !found || !entities.Scalar( index, "spawnflags", flags, found ) ||
				 ( flags != 0.0f && flags != 1.0f ) ) {
				common->Warning( "jkxQ3Convert: invalid or excessive JK2 combat point %d", index );
				return false;
			}
			for ( int axis = 0; axis < 3; ++axis ) {
				if ( !( marker.origin[ axis ] >= -1000000.0f && marker.origin[ axis ] <= 1000000.0f ) ) {
					common->Warning( "jkxQ3Convert: invalid JK2 combat point %d origin", index );
					return false;
				}
			}
			marker.combatPoint		= true;
			marker.combatPointFlags = int( flags );
			marker.sourceEntity		= index;
			runners.entries.Append( marker );
			continue;
		}
		const jk2ArsenalPickup_t *arsenalPickup = classname != NULL ? JK2ArsenalPickup( entities, *classname ) : NULL;
		if ( arsenalPickup != NULL ) {
			if ( ++candidates > RUNNER_LIMIT ) {
				common->Warning( "jkxQ3Convert: JK2 runner candidate limit %d exceeded at source entity %d",
								 RUNNER_LIMIT, index );
				return false;
			}
			mapScriptRunner_t pickup = { };
			pickup.sourceEntity		 = index;
			pickup.arsenalPickupSlot = arsenalPickup->slot;
			pickup.arsenalAmmoOnly	 = arsenalPickup->ammoOnly;
			float count				 = 0.0f;
			float flags				 = 0.0f;
			bool  found				 = false;
			if ( fileSystem->ReadFile( "def/arsenal_pickups.def", NULL ) <= 0 ||
				 !entities.Vector( index, "origin", pickup.origin, found ) || !found ||
				 !entities.Scalar( index, "angle", pickup.actorYaw, found ) ||
				 !entities.Scalar( index, "count", count, found ) || count < 0.0f || count > 1000000.0f ||
				 count != float( int( count ) ) || !entities.Scalar( index, "spawnflags", flags, found ) ||
				 flags < 0.0f || flags > 65535.0f || flags != float( int( flags ) ) ||
				 !RunnerText( entities, index, "targetname", pickup.targetName, sizeof( pickup.targetName ) ) ||
				 !RunnerText( entities, index, "script_targetname", pickup.scriptTargetName,
							  sizeof( pickup.scriptTargetName ) ) ||
				 !RunnerText( entities, index, "target", pickup.relayTarget, sizeof( pickup.relayTarget ) ) ||
				 entities.Find( index, "angles" ) != NULL || entities.Find( index, "usescript" ) != NULL ||
				 entities.Find( index, "spawnscript" ) != NULL ) {
				common->Warning( "jkxQ3Convert: unsupported historical JK2 arsenal pickup %d or missing native bundle",
								 index );
				return false;
			}
			pickup.arsenalPickupCount = int( count );
			pickup.arsenalPickupFlags = int( flags );
			runners.entries.Append( pickup );
			continue;
		}
		const bool battery	   = classname != NULL && entities.Equal( *classname, "item_battery" );
		const bool blasterAmmo = classname != NULL && entities.Equal( *classname, "ammo_blaster" );
		if ( battery || blasterAmmo ) {
			if ( ++candidates > RUNNER_LIMIT ) {
				common->Warning( "jkxQ3Convert: JK2 runner candidate limit %d exceeded at source entity %d",
								 RUNNER_LIMIT, index );
				return false;
			}
			mapScriptRunner_t pickup		 = { };
			const int		  skillFlagShift = 8;
			const int		  skillFlagMask	 = 7 << skillFlagShift;
			const int		  expectedFields = 2 + int( entities.Find( index, "targetname" ) != NULL ) +
											   int( entities.Find( index, "angle" ) != NULL ) +
											   int( entities.Find( index, "count" ) != NULL ) +
											   int( entities.Find( index, "spawnflags" ) != NULL );
			float			  count			 = 0.0f;
			float			  flags			 = 0.0f;
			bool			  found			 = false;
			if ( !( battery ? haveLooseBattery : haveLooseBlasterAmmo ) ||
				 entities.Entity( index )->pairCount != expectedFields ||
				 !entities.Vector( index, "origin", pickup.origin, found ) || !found ||
				 !entities.Scalar( index, "angle", pickup.actorYaw, found ) ||
				 !entities.Scalar( index, "count", count, found ) || count < 0.0f || count > 1000000.0f ||
				 count != float( int( count ) ) || !entities.Scalar( index, "spawnflags", flags, found ) ||
				 flags < 0.0f || flags > 65535.0f || flags != float( int( flags ) ) ||
				 ( int( flags ) & ~skillFlagMask ) != 0 ||
				 !RunnerText( entities, index, "targetname", pickup.targetName, sizeof( pickup.targetName ) ) ) {
				common->Warning( "jkxQ3Convert: deferred JK2 loose %s pickup %d (source fields or missing bundle)",
								 battery ? "battery" : "blaster ammo", index );
				++deferred;
				continue;
			}
			pickup.sourceEntity	  = index;
			pickup.pickupKind	  = battery ? MAP_PICKUP_BATTERY : MAP_PICKUP_BLASTER_AMMO;
			pickup.pickupCount	  = int( count );
			pickup.excludedSkills = int( flags ) >> skillFlagShift;
			runners.entries.Append( pickup );
			++loosePickupCount;
			continue;
		}
		if ( classname != NULL && entities.Equal( *classname, "target_secret" ) ) {
			mapScriptRunner_t	   secret = { };
			float				   total  = 0;
			bool				   found  = false;
			campaignSoundContext_t sounds = { assets, sceneStem, runners.sounds };
			if ( ++candidates > RUNNER_LIMIT || !entities.Vector( index, "origin", secret.origin, found ) || !found ||
				 !entities.Scalar( index, "count", total, found ) || !found || total < 1 || total > 65535 ||
				 total != float( int( total ) ) ||
				 !RunnerText( entities, index, "targetname", secret.targetName, sizeof( secret.targetName ) ) ||
				 secret.targetName[ 0 ] == '\0' ||
				 !CollectCampaignSound( "sound/interface/secret_area", 0, ICARUS_SOUND_ATTENUATED, secret.triggerSound,
										&sounds ) ) {
				common->Warning( "jkxQ3Convert: cannot bind JK2 secret target %d", index );
				return false;
			}
			secret.sourceEntity = index;
			secret.count		= int( total );
			secret.secret		= true;
			runners.entries.Append( secret );
			continue;
		}
		if ( classname != NULL && entities.Equal( *classname, "misc_gas_tank" ) ) {
			mapScriptRunner_t tank	 = { };
			float			  health = 20;
			float			  radius = 48;
			float			  damage = 32;
			bool			  found	 = false;
			if ( ++candidates > RUNNER_LIMIT || !entities.Vector( index, "origin", tank.origin, found ) || !found ||
				 !entities.Scalar( index, "angle", tank.actorYaw, found ) ||
				 ( entities.Find( index, "health" ) != NULL && !entities.Scalar( index, "health", health, found ) ) ||
				 ( entities.Find( index, "splashRadius" ) != NULL &&
				   !entities.Scalar( index, "splashRadius", radius, found ) ) ||
				 ( entities.Find( index, "splashDamage" ) != NULL &&
				   !entities.Scalar( index, "splashDamage", damage, found ) ) ||
				 health < 0 || health > 1000000 || health != float( int( health ) ) ||
				 !RunnerText( entities, index, "targetname", tank.targetName, sizeof( tank.targetName ) ) ||
				 !RunnerText( entities, index, "target", tank.relayTarget, sizeof( tank.relayTarget ) ) ) {
				common->Warning( "jkxQ3Convert: cannot bind JK2 gas tank %d", index );
				return false;
			}
			tank.gasTankLargeBlast = radius == 72 && damage == 50;
			if ( !tank.gasTankLargeBlast && ( radius != 48 || damage != 32 ) ) {
				common->Warning( "jkxQ3Convert: unsupported JK2 gas-tank splash %d", index );
				return false;
			}
			campaignSoundContext_t sounds = { assets, sceneStem, runners.sounds };
			if ( !CollectCampaignSound( "sound/weapons/explosions/cargoexplode.wav", 0, ICARUS_SOUND_DEFAULT,
										tank.breakableSound, &sounds ) ) {
				return false;
			}
			tank.sourceEntity	  = index;
			tank.gasTank		  = true;
			tank.breakable		  = true;
			tank.breakableHealth  = int( health );
			tank.placedScale[ 0 ] = 1;
			tank.placedScale[ 1 ] = 1;
			tank.placedScale[ 2 ] = 1;
			idStr::Copynz( tank.placedSource, "models/map_objects/imp_mine/tank.md3", sizeof( tank.placedSource ) );
			runners.entries.Append( tank );
			continue;
		}
		const bool			  activate	 = classname != NULL && entities.Equal( *classname, "target_activate" );
		const bool			  deactivate = classname != NULL && entities.Equal( *classname, "target_deactivate" );
		const bool			  counter	 = classname != NULL && entities.Equal( *classname, "target_counter" );
		const bool			  checkpoint  = classname != NULL && entities.Equal( *classname, "target_autosave" );
		const bool			  triggerOnce = classname != NULL && entities.Equal( *classname, "trigger_once" );
		const bool trigger = triggerOnce || ( classname != NULL && entities.Equal( *classname, "trigger_multiple" ) );
		const bool			  frameStatic = classname != NULL && entities.Equal( *classname, "func_static" ) &&
											entities.Find( index, "script_targetname" ) != NULL &&
											entities.Find( index, "endframe" ) != NULL &&
											entities.Find( index, "usescript" ) == NULL;
		const bool sourceExplodingCrate = classname != NULL && entities.Equal( *classname, "misc_exploding_crate" );
		const bool bridgeCrate			= index == 83 && sourceExplodingCrate;
		const bool fuelCrate = ( index == 171 || index == 1389 ) && sourceExplodingCrate && IsKejimPostExit( entities );
		const entityString_t *sourceModel = entities.Find( index, "model" );
		const bool generatorModel		  = classname != NULL && entities.Equal( *classname, "misc_model_breakable" ) &&
											sourceModel != NULL &&
											entities.Equal( *sourceModel, "models/map_objects/kejim/generator.md3" );
		const bool breakableGenerator = classname != NULL && entities.Equal( *classname, "misc_model_breakable" ) &&
										sourceModel != NULL &&
										entities.Equal( *sourceModel, "models/map_objects/kejim/generator_big.md3" );
		const bool usable = ( classname != NULL && entities.Equal( *classname, "func_usable" ) ) || frameStatic;
		const entityString_t *wallTarget = entities.Find( index, "targetname" );
		const bool			  coreField	 = wallTarget != NULL && entities.Equal( *wallTarget, "core_control_shield" );
		const bool generatorField		 = wallTarget != NULL && entities.Equal( *wallTarget, "generator_force_field" );
		const bool exitField			 = wallTarget != NULL && entities.Equal( *wallTarget, "exit_force_field" );
		const bool forceField			 = ( exitField || coreField || generatorField ) && classname != NULL &&
										   entities.Equal( *classname, "func_wall" );
		const bool			  door	  = classname != NULL && entities.Equal( *classname, "func_door" );
		const bool			  breakable = classname != NULL && entities.Equal( *classname, "func_breakable" );
		const int			  doorCrusher = 4;
		const int			  doorToggle  = 8;
		const int			  doorStartOpen = 1;
		const int			  doorLocked  = 16;
		const bool			  delayedTarget = classname != NULL && entities.Equal( *classname, "target_delay" );
		const bool			  relay			= activate || deactivate || counter || checkpoint || delayedTarget ||
											  ( classname != NULL && entities.Equal( *classname, "target_relay" ) );
		const bool smallShield			 = classname != NULL && entities.Equal( *classname, "item_shield_sm_instant" );
		const bool largeShield			 = classname != NULL && entities.Equal( *classname, "item_shield_lrg_instant" );
		const bool			  bacta		 = classname != NULL && entities.Equal( *classname, "item_bacta" );
		const bool			  goggles	 = classname != NULL && entities.Equal( *classname, "item_la_goggles" );
		const bool shieldStation		 = classname != NULL && entities.Equal( *classname, "misc_shield_floor_unit" );
		const bool ammoStation			 = classname != NULL && entities.Equal( *classname, "misc_ammo_floor_unit" );
		const bool floorStation			 = shieldStation || ammoStation;
		const bool			  placedScenery = classname != NULL && entities.Equal( *classname, "misc_model_static" );
		const bool			  placedModel = classname != NULL &&
											( placedScenery || entities.Equal( *classname, "misc_model_breakable" ) ) &&
											SimplePlacedModel( entities, index );
		const bool			  cargo	   = classname != NULL && entities.Equal( *classname, "misc_model_cargo_small" );
		const bool			  ammoRack = classname != NULL && entities.Equal( *classname, "misc_model_ammo_rack" );
		const bool			  gunRack  = classname != NULL && entities.Equal( *classname, "misc_model_gun_rack" );
		char				  securityAlias[ 128 ];
		const bool			  securityCamera =
			classname != NULL && entities.Equal( *classname, "misc_camera" ) &&
			RunnerText( entities, index, "targetname", securityAlias, sizeof( securityAlias ) ) &&
			idStr::Icmpn( securityAlias, "sec_cam", 7 ) == 0;
		const entityString_t *pointName = entities.Find( index, "targetname" );
		const bool			  sourceBeam = classname != NULL && entities.Equal( *classname, "fx_target_beam" );
		const bool			  electricalBeam =
			classname != NULL && pointName != NULL && entities.Equal( *classname, "fx_runner" ) &&
			( entities.Equal( *pointName, "generator_electricity" ) || entities.Equal( *pointName, "gen_fx" ) );
		const bool mouseBolt = classname != NULL && pointName != NULL && entities.Equal( *classname, "fx_runner" ) &&
							   entities.Equal( *pointName, "mousebolt" );
		const entityString_t *trailEffectSource = entities.Find( index, "fxFile" );
		const bool			  generatorTrail =
			trailEffectSource != NULL && entities.Equal( *trailEffectSource, "env/exp_fire_trail_lg" );
		const bool walkwayTrail = classname != NULL && pointName != NULL &&
								  entities.Equal( *classname, "fx_explosion_trail" ) && firstWalkwayPost &&
								  ( ( generatorTrail && entities.Equal( *pointName, "fireball" ) ) ||
									( trailEffectSource == NULL && entities.Equal( *pointName, "hall_trail" ) ) );
		const bool			  coreBeam	 = index == 76 && classname != NULL && pointName != NULL &&
										   entities.Equal( *classname, "fx_runner" ) &&
										   entities.Equal( *pointName, "info_beam_one" );
		const bool refTag = classname != NULL && entities.Equal( *classname, "ref_tag" );
		int					  tubeStage	 = 0;
		if ( classname != NULL && entities.Equal( *classname, "fx_runner" ) && pointName != NULL ) {
			for ( int stage = 1; stage <= 3; ++stage ) {
				if ( entities.Equal( *pointName, va( "tube_level%d", stage ) ) ) {
					tubeStage = stage;
					break;
				}
			}
		}
		const walkwayExplosionSource_t *walkwayExplosion = PostWalkwayExplosion( index );
		if ( walkwayExplosion != NULL && !IsKejimPostExit( entities ) ) {
			walkwayExplosion = NULL;
		}
		const bool tubeBurst	= classname != NULL && entities.Equal( *classname, "fx_runner" ) && pointName != NULL &&
								  entities.Equal( *pointName, "tubes_explode" );
		const postFuelSmoke_t *fuelSmoke = IsKejimPostExit( entities ) ? PostFuelSmoke( index ) : NULL;
		const postFuelPulse_t *fuelPulse =
			classname != NULL && pointName != NULL && entities.Equal( *classname, "fx_runner" ) ? PostFuelPulse( index )
																								: NULL;
		if ( fuelPulse != NULL && !entities.Equal( *pointName, fuelPulse->alias ) ) {
			fuelPulse = NULL;
		}
		const postHallSteam_t *hallSteam =
			classname != NULL && pointName != NULL && entities.Equal( *classname, "fx_runner" ) ? PostHallSteam( index )
																								: NULL;
		if ( hallSteam != NULL && !entities.Equal( *pointName, hallSteam->alias ) ) {
			hallSteam = NULL;
		}
		const bool coolantSteam = classname != NULL && entities.Equal( *classname, "fx_runner" ) && pointName != NULL &&
								  entities.Equal( *pointName, "coolant" );
		const bool cameraTrackCorner	 = classname != NULL && pointName != NULL &&
										   entities.Equal( *classname, "path_corner" ) &&
										   ( ( index == 1655 && entities.Equal( *pointName, "fyyar_pan_track1" ) ) ||
											 ( index == 1657 && entities.Equal( *pointName, "fyyar_pan_track2" ) ) );
		const bool			  cockpitSpeaker =
			classname != NULL && entities.Equal( *classname, "target_speaker" ) && pointName != NULL &&
			( entities.Equal( *pointName, "cin1_sound1" ) || entities.Equal( *pointName, "cin1_sound2" ) );
		const cinematicAudioSource_t *cinematicAudio = KejimAudioSource( index );
		if ( cinematicAudio != NULL &&
			 ( classname == NULL || pointName == NULL || !entities.Equal( *classname, cinematicAudio->classname ) ||
			   !entities.Equal( *pointName, cinematicAudio->alias ) ) ) {
			cinematicAudio = NULL;
		}
		const bool			  lookPoint =
			classname != NULL && entities.Equal( *classname, "info_notnull" ) && pointName != NULL &&
			( entities.Equal( *pointName, "jan_focus1" ) || entities.Equal( *pointName, "jan_focus2" ) ||
			  entities.Equal( *pointName, "kyle_focus1" ) || entities.Equal( *pointName, "kyle_focus2" ) );
		const char *const crystalAliases[] = { "cry01", "cry12", "cry11", "cry10", "cry09", "cry13", "cry14",
											   "cry04", "cry07", "cry03", "cry06", "cry02", "cry05", "cry08" };
		const int		  crystalSlot =
			index >= 489 && index <= 495 ? index - 489 : ( index >= 669 && index <= 675 ? index - 669 + 7 : -1 );
		const bool crystalPod =
			crystalSlot >= 0 && classname != NULL && entities.Equal( *classname, "misc_model_breakable" ) &&
			entities.Find( index, "script_targetname" ) != NULL &&
			entities.Equal( *entities.Find( index, "script_targetname" ), crystalAliases[ crystalSlot ] );
		const bool crystalCutter = index == 146 && classname != NULL && pointName != NULL &&
								   entities.Equal( *classname, "misc_model_breakable" ) &&
								   entities.Equal( *pointName, "crystal_cutter" );
		const bool crystalMover = ( index == 149 || index == 1713 || index == 1714 ) && classname != NULL &&
								  entities.Equal( *classname, "misc_model_breakable" );
		const entityString_t *sourceUse	  = entities.Find( index, "usescript" );
		const bool			  dangerBlock = classname != NULL && entities.Equal( *classname, "func_static" ) &&
											pointName != NULL && entities.Equal( *pointName, "dangerblocks" ) &&
											sourceUse != NULL && entities.Equal( *sourceUse, "kejim_base/block_move" );
		const int  crateOffset = index - 1604;
		const bool cratePart =
			usable && crateOffset >= 0 && crateOffset < 24 && ( crateOffset % 6 == 2 || crateOffset % 6 == 4 );
		const entityString_t *moverAlias = entities.Find( index, "script_targetname" );
		const bool			  examinerMover =
			kejimTurretMap && !firstWalkwayPost && classname != NULL && entities.Equal( *classname, "func_static" ) &&
			moverAlias != NULL &&
			( entities.Equal( *moverAlias, "bed1_model" ) || entities.Equal( *moverAlias, "bed2_model" ) ||
			  entities.Equal( *moverAlias, "bed3_model" ) || entities.Equal( *moverAlias, "bed4_model" ) );
		const bool radarDish	 = firstWalkwayPost && classname != NULL &&
								   entities.Equal( *classname, "misc_model_breakable" ) && moverAlias != NULL &&
								   entities.Equal( *moverAlias, "radar_dish" );
		const bool radarDishClip = firstWalkwayPost && classname != NULL &&
								   entities.Equal( *classname, "func_static" ) && moverAlias != NULL &&
								   entities.Equal( *moverAlias, "radar_dish1" );
		const bool scriptedMover =
			examinerMover ||
			( ( cratePart || ( classname != NULL && entities.Equal( *classname, "func_static" ) ) ) &&
			  moverAlias != NULL && entities.Find( index, "origin" ) != NULL &&
			  entities.Find( index, "model2" ) == NULL && entities.Find( index, "usescript" ) == NULL &&
			  entities.Find( index, "endframe" ) == NULL );
		const int navGoalSize = classname != NULL ? NavGoalSize( entities, *classname ) : 0;
		const bool walkwayKyle = index == 1832 && classname != NULL && pointName != NULL &&
								 entities.Equal( *classname, "NPC_Kyle" ) &&
								 entities.Equal( *pointName, "ww_fake_kyle" );
		const bool cinematic2Actor =
			classname != NULL &&
			( ( index == 1283 && entities.Equal( *classname, "NPC_Kyle" ) ) ||
			  ( index == 1298 && entities.Equal( *classname, "NPC_Galak" ) ) ||
			  ( ( index == 1291 || index == 1296 || index == 1347 || index == 1348 || index == 1683 ) &&
				entities.Equal( *classname, "NPC_Imperial" ) ) );
		const bool cinematic3Actor =
			classname != NULL && ( ( index == 1472 && entities.Equal( *classname, "NPC_Kyle" ) ) ||
								   ( index == 1473 && entities.Equal( *classname, "NPC_Jan" ) ) ||
								   ( index == 1702 && entities.Equal( *classname, "NPC_MonMothma" ) ) );
		const bool			  probeDroid   = classname != NULL && entities.Equal( *classname, "NPC_Droid_Probe" );
		const bool jan		   = classname != NULL && entities.Equal( *classname, "NPC_Jan" );
		const bool			  kyle		  = classname != NULL && entities.Equal( *classname, "NPC_Kyle" );
		const entityString_t *npcTarget	  = ( jan || kyle ) ? entities.Find( index, "NPC_targetname" ) : NULL;
		const bool			  cockpitJan  = jan && npcTarget != NULL && entities.Equal( *npcTarget, "cinematic1_jan" );
		const bool			  stormtrooper = classname != NULL && entities.Equal( *classname, "NPC_Stormtrooper" );
		const bool crystalGuard = stormtrooper && pointName != NULL && entities.Equal( *pointName, "crystal_enemies" );
		const bool interrogator = classname != NULL && entities.Equal( *classname, "NPC_Droid_Interrogator" );
		const bool cutterGuard = stormtrooper && pointName != NULL && entities.Equal( *pointName, "cutter_enemies" );
		const bool fieldRunner = stormtrooper && pointName != NULL && entities.Equal( *pointName, "podenemies" ) &&
								 ( index == 218 || index == 1016 );
		const bool turretRunner = stormtrooper && pointName != NULL && entities.Equal( *pointName, "podenemies" ) &&
								  ( index == 1012 || index == 1013 );
		const bool podOfficer = index == 220 && classname != NULL && entities.Equal( *classname, "NPC_Imperial" );
		const bool podSentry	 = index == 222 || index == 1564 || index == 1565;
		const bool coolantSentry = index == 224 || index == 1011;
		const bool sentry		 = ( podSentry || coolantSentry ) && classname != NULL && pointName != NULL &&
								   entities.Equal( *classname, "NPC_Droid_Sentry" ) &&
								   entities.Equal( *pointName, podSentry ? "podenemies" : "coolant_enemies" );
		const bool podGuard	  = pointName != NULL && entities.Equal( *pointName, "podenemies" ) &&
								( podOfficer || ( stormtrooper && ( index == 219 || index == 223 || index == 1015 ) ) );
		const bool elevatorGuard = stormtrooper && pointName != NULL && ( index == 1037 || index == 1038 ) &&
								   entities.Equal( *pointName, "evelator_enemies" );
		const bool boothPatrol =
			stormtrooper && index == 97 && pointName != NULL && entities.Equal( *pointName, "patroling1" );
		const bool boothOfficer	  = index == 335 && classname != NULL && pointName != NULL &&
									entities.Equal( *classname, "NPC_Imperial" ) &&
									entities.Equal( *pointName, "patroling1" );
		const bool walkwayTrooper = stormtrooper && ( index == 180 || index == 855 ) && pointName != NULL &&
									entities.Equal( *pointName, "spawn_squad14" ) && IsKejimPostExit( entities );
		const bool towerWave  = pointName != NULL && entities.Equal( *pointName, "spawn_tower_troops1" ) &&
								( index == 137 || index == 341 || index == 787 || index == 788 );
		const bool upperGuard = stormtrooper && pointName != NULL && ( index == 337 || index == 793 || index == 794 ) &&
								entities.Equal( *pointName, "spawn_upper_troops" );
		const entityString_t   *npcDeathTarget = entities.Find( index, "NPC_target" );
		const postDeathDonor_t *deathDonor =
			npcDeathTarget != NULL && entities.Equal( *npcDeathTarget, "st_death" ) ? PostDeathDonor( index ) : NULL;
		const bool warehouseGuard = stormtrooper && pointName != NULL &&
									( index == 325 || index == 814 || index == 815 ) &&
									entities.Equal( *pointName, "spawn_warehouse_troop" );
		const bool imperial	  = classname != NULL && entities.Equal( *classname, "NPC_Imperial" );
		const bool alarmExtra = firstWalkwayPost && pointName != NULL && entities.Equal( *pointName, "extra_guys1" ) &&
								( stormtrooper || imperial );
		const bool generatorGuard = firstWalkwayPost && pointName != NULL &&
									entities.Equal( *pointName, "spawn_squad18" ) && ( stormtrooper || imperial );
		const bool postSquad	  = firstWalkwayPost && pointName != NULL && ( stormtrooper || imperial ) &&
									!generatorGuard && !walkwayTrooper &&
									IsPostTriggeredHumanoid( entities, index, *pointName );
		const bool rescueGuard	  = stormtrooper && pointName != NULL &&
									( index == 299 || index == 864 || index == 949 ) &&
									entities.Equal( *pointName, "spawn_jan_troops" );
		const postCoreTroop_t *coreTroop = pointName != NULL && ( entities.Equal( *pointName, "spawn_core_troops" ) ||
																  entities.Equal( *pointName, "squad9" ) )
											   ? FindPostCoreTroop( index )
											   : NULL;
		const bool monitorOfficer = index == 1739 && classname != NULL && entities.Equal( *classname, "NPC_Imperial" );
		const bool monitorGuard =
			pointName != NULL && entities.Equal( *pointName, "spawn_monitor_troops" ) &&
			( monitorOfficer || ( stormtrooper && ( index == 289 || ( index >= 881 && index <= 883 ) || index == 1738 ||
													index == 1740 || index == 1741 ) ) );
		const bool coolantTrooper =
			stormtrooper && pointName != NULL && entities.Equal( *pointName, "coolant_enemies" );
		const bool			  coolantGuard = coolantTrooper && ( index == 1008 || index == 1009 );
		const bool			  catwalkGuard = coolantTrooper && ( index == 1010 || index == 1046 );
		const entityString_t *guardTarget  = stormtrooper ? entities.Find( index, "NPC_targetname" ) : NULL;
		const bool			  shuttleGuard = guardTarget != NULL && ( entities.Equal( *guardTarget, "st_guard1" ) ||
																	  entities.Equal( *guardTarget, "st_guard2" ) );
		const bool labMiner = guardTarget != NULL && pointName != NULL && entities.Equal( *pointName, "lab_miners" ) &&
							  ( ( index == 210 && entities.Equal( *guardTarget, "miner2" ) ) ||
								( index == 1031 && entities.Equal( *guardTarget, "miner1" ) ) );
		const bool			  baseAmbushCrouched = guardTarget != NULL && entities.Equal( *guardTarget, "ambush_st2" );
		const bool			  baseAmbushGuard =
			guardTarget != NULL && ( baseAmbushCrouched || entities.Equal( *guardTarget, "ambush_st1" ) ||
									 entities.Equal( *guardTarget, "shoot_glass" ) );
		const bool cockpitKyle = kyle && npcTarget != NULL && entities.Equal( *npcTarget, "cinematic1_kyle" );
		const bool ceilingTurret = kejimTurretMap && classname != NULL && entities.Equal( *classname, "misc_turret" );
		const bool emplaced	   = classname != NULL && entities.Equal( *classname, "emplaced_gun" );
		const entityString_t *keyMessage   = entities.Find( index, "message" );
		const bool			  carriesKey1  = keyMessage != NULL && entities.Equal( *keyMessage, "key1" );
		const bool			  baseSecurityPanel =
			carriesKey1 && classname != NULL && entities.Equal( *classname, "misc_security_panel" );
		const entityString_t *officerAlias		  = carriesKey1 ? entities.Find( index, "NPC_targetname" ) : NULL;
		const bool			  baseSecurityOfficer = officerAlias != NULL && classname != NULL &&
													entities.Equal( *classname, "NPC_Imperial" ) &&
													entities.Equal( *officerAlias, "ambush_io" );
		int additionalKey = 0;
		if ( keyMessage != NULL ) {
			if ( ( index == 215 || index == 216 ) && entities.Equal( *keyMessage, "key2" ) ) {
				additionalKey = 2;
			}
			if ( ( index == 195 || index == 208 ) && entities.Equal( *keyMessage, "key3" ) ) {
				additionalKey = 3;
			}
			if ( ( index == 192 || index == 193 ) && entities.Equal( *keyMessage, "key4" ) ) {
				additionalKey = 4;
			}
		}
		const int  hurtFalling		= 32;
		const int  hurtNoProtection = 8;
		const bool hurtBrush		= classname != NULL && entities.Equal( *classname, "trigger_hurt" );
		const bool sourceHurt		= hurtBrush && pointName != NULL;
		const bool coolantHurt = sourceHurt && entities.Equal( *pointName, "c_hurt" );
		const bool walkwayHurt =
			sourceHurt && ( index == 19 || index == 33 ) && entities.Equal( *pointName, "ww_death" );
		const bool generatorHurt =
			sourceHurt && entities.Equal( *pointName, "gen_hurt" ) && ( index == 238 || index == 648 || index == 1054 );
		const bool sourceGlass	= classname != NULL && entities.Equal( *classname, "func_glass" );
		const bool location		= classname != NULL && entities.Equal( *classname, "trigger_location" );
		const bool tripMine		= classname != NULL && entities.Equal( *classname, "misc_trip_mine" );
		const bool baseTripMine =
			tripMine && index == 211 && pointName != NULL && entities.Equal( *pointName, "trip1" );
		const bool postMouse = firstWalkwayPost && pointName != NULL && entities.Equal( *pointName, "spawn_squad18" ) &&
							   classname != NULL && entities.Equal( *classname, "NPC_Droid_Mouse" );
		const bool mouseSpawner =
			postMouse || ( index == 644 && classname != NULL && entities.Equal( *classname, "NPC_Droid_Mouse" ) );
		const bool gonk =
			classname != NULL && entities.Equal( *classname, "NPC_Droid_Gonk" ) && IsKejimPostExit( entities );
		const kejimBeamTrain_t *trainIdentity = KejimBeamTrain( index );
		const kejimBeamTrain_t *beamTrain	  = trainIdentity != NULL && classname != NULL && pointName != NULL &&
														entities.Equal( *classname, "func_train" ) &&
														entities.Equal( *pointName, trainIdentity->alias )
													? trainIdentity
													: NULL;
		if ( !relay && !trigger && !usable && !door && !breakable && !sourceExplodingCrate && !generatorModel &&
			 !breakableGenerator && !jan && !cockpitKyle && !walkwayKyle && !cinematic2Actor && !cinematic3Actor &&
			 !shuttleGuard && additionalKey == 0 && !sourceGlass && !location && !tripMine && !baseAmbushGuard &&
			 !crystalGuard && !cutterGuard && !sentry && !interrogator && !fieldRunner && !turretRunner && !podGuard &&
			 !coolantGuard && !catwalkGuard && !elevatorGuard && deathDonor == NULL && !walkwayTrooper && !towerWave &&
			 !upperGuard && !warehouseGuard && !generatorGuard && !postSquad && !monitorGuard && coreTroop == NULL &&
			 !alarmExtra && !rescueGuard && !boothPatrol && !boothOfficer && !labMiner && !coolantHurt &&
			 !generatorHurt && !walkwayHurt && !hurtBrush && !baseSecurityPanel && !baseSecurityOfficer && !emplaced &&
			 !ceilingTurret && !refTag && !cameraTrackCorner && !lookPoint && !cockpitSpeaker &&
			 cinematicAudio == NULL && !sourceBeam && !coreBeam && !mouseBolt && !electricalBeam && !walkwayTrail &&
			 !forceField && !smallShield && !largeShield && !bacta && !goggles && !floorStation && !placedModel &&
			 !radarDish && !cargo && !ammoRack && !gunRack && !securityCamera && !coolantSteam && hallSteam == NULL &&
			 fuelPulse == NULL && fuelSmoke == NULL && !tubeBurst && walkwayExplosion == NULL && tubeStage == 0 &&
			 beamTrain == NULL && !mouseSpawner && !gonk && !probeDroid && !scriptedMover && !dangerBlock &&
			 !crystalMover && !crystalCutter && !crystalPod && navGoalSize == 0 &&
			 ( classname == NULL || !entities.Equal( *classname, "target_scriptrunner" ) ) ) {
			continue;
		}
		if ( ++candidates > RUNNER_LIMIT ) {
			common->Warning( "jkxQ3Convert: JK2 runner candidate limit %d exceeded at source entity %d", RUNNER_LIMIT,
							 index );
			return false;
		}
		mapScriptRunner_t runner = { };
		runner.sourceEntity		 = index;
		float count				 = emplaced ? 999 : ( floorStation ? 0 : ( counter ? 2 : 1 ) );
		float flags				 = 0;
		bool  found;
		bool  hasRunnerOrigin;
		char  callback[ 512 ];
		if ( !RunnerText( entities, index, "targetname", runner.targetName, sizeof( runner.targetName ) ) ||
			 !RunnerText( entities, index, "script_targetname", runner.scriptTargetName,
						  sizeof( runner.scriptTargetName ) ) ||
			 !RunnerText( entities, index, "usescript", callback, sizeof( callback ) ) ||
			 !entities.Vector( index, "origin", runner.origin, hasRunnerOrigin ) ||
			 !entities.Scalar( index, "count", count, found ) ||
			 !entities.Scalar( index, "spawnflags", flags, found ) ||
			 !entities.Scalar( index, "delay", runner.delay, found ) ||
			 !entities.Scalar( index, "wait", runner.wait, found ) || count < ( emplaced || floorStation ? 0 : -1 ) ||
			 count > ( emplaced || floorStation ? 1000000 : 65536 ) || flags < 0 || flags > 65535 ||
			 count != float( int( count ) ) || flags != float( int( flags ) ) || runner.delay < 0 ||
			 runner.delay > ( electricalBeam ? 60000 : ( fuelPulse != NULL ? fuelPulse->delay : 600 ) ) ||
			 runner.wait < ( relay || trigger || door ? -600 : 0 ) || runner.wait > 600 ) {
			common->Warning( "jkxQ3Convert: deferred %s entity %d with invalid source fields",
							 relay ? "relay" : "runner", index );
			if ( relay ) {
				++deferredRelays;
			} else {
				++deferred;
			}
			continue;
		}
		if ( location ) {
			char	   modelName[ 32 ];
			int		   modelIndex;
			bspModel_t model;
			bspBrush_t brush;
			if ( !RunnerText( entities, index, "message", runner.locationName, sizeof( runner.locationName ) ) ||
				 runner.locationName[ 0 ] == '\0' ||
				 !RunnerText( entities, index, "model", modelName, sizeof( modelName ) ) || modelName[ 0 ] != '*' ||
				 !ModelIndex( modelName + 1, bsp.RecordCount( LUMP_MODELS ), modelIndex ) || modelIndex == 0 ||
				 !bsp.ReadModel( modelIndex, model ) || model.brushCount != 1 ||
				 !bsp.ReadBrush( model.firstBrush, brush ) || brush.sideCount != 6 ) {
				common->Warning( "jkxQ3Convert: deferred location %d (requires one rectangular brush and a name)",
								 index );
				continue;
			}
			bool rectangular = true;
			for ( int sideIndex = 0; sideIndex < 6 && rectangular; ++sideIndex ) {
				bspBrushSide_t side;
				bspPlane_t	   plane;
				const int	   axis	 = sideIndex / 2;
				const int	   bound = sideIndex % 2;
				const float	   sign	 = bound == 0 ? -1.0f : 1.0f;
				if ( !bsp.ReadBrushSide( brush.firstSide + sideIndex, side ) || !bsp.ReadPlane( side.plane, plane ) ) {
					rectangular = false;
					break;
				}
				for ( int component = 0; component < 3; ++component ) {
					rectangular &= plane.normal[ component ] == ( component == axis ? sign : 0.0f );
				}
				runner.locationBounds[ bound ][ axis ] = sign * plane.distance + runner.origin[ axis ];
				if ( bound == 1 && runner.locationBounds[ 0 ][ axis ] >= runner.locationBounds[ 1 ][ axis ] ) {
					rectangular = false;
				}
			}
			if ( rectangular ) {
				runners.entries.Append( runner );
			} else {
				common->Warning( "jkxQ3Convert: deferred nonrectangular location %d", index );
			}
			continue;
		}
		if ( securityCamera ) {
			if ( !haveSecurityBundle ) {
				common->Warning( "jkxQ3Convert: deferred security camera %d (missing assets)", index );
				++deferred;
				continue;
			}
			const int before = runners.entries.Num( );
			if ( callback[ 0 ] != '\0' ||
				 !ReadSecurityCamera( entities, sourceTargets, index, int( flags ), work, runner, runners ) ) {
				common->Warning( "jkxQ3Convert: invalid security camera %d or source aim/cycle links", index );
				return false;
			}
			beamTrainCount += runners.entries.Num( ) - before;
			runners.entries.Append( runner );
			++securityCount;
			continue;
		}
		if ( cargo ) {
			const int sourceFlags = int( flags );
			const int skillMask	  = 256 | 512 | 1024;
			if ( !haveCargoBundle || ( sourceFlags & ~( 15 | skillMask ) ) != 0 ||
				 !SimplePlacedModel( entities, index ) || !ReadPlacedModel( entities, index, false, 1, runner ) ||
				 idStr::Icmp( runner.placedSource, "models/map_objects/kejim/cargo_small.md3" ) != 0 ) {
				common->Warning( "jkxQ3Convert: deferred JK2 cargo %d with missing assets or unsupported fields",
								 index );
				++deferred;
				continue;
			}
			runner.cargo		  = true;
			runner.cargoDrops	  = sourceFlags & 15;
			runner.excludedSkills = ( sourceFlags & skillMask ) >> 8;
			runners.entries.Append( runner );
			continue;
		}
		if ( ammoRack || gunRack ) {
			if ( !haveRackBundle ) {
				common->Warning( "jkxQ3Convert: deferred JK2 rack %d (missing rack or E-11 asset bundle)", index );
				++deferred;
				continue;
			}
			if ( !PrepareRack( entities, index, gunRack, int( flags ), runner ) ) {
				common->Warning( "jkxQ3Convert: deferred JK2 rack %d with unsupported model, fields or flags", index );
				++deferred;
				continue;
			}
			runners.entries.Append( runner );
			continue;
		}
		if ( placedModel && flags <= ( placedScenery ? 0 : 1 ) ) {
			if ( !ReadPlacedModel( entities, index, placedScenery, int( flags ), runner ) ) {
				common->Warning( "jkxQ3Convert: deferred unsupported placed model %d", index );
				++deferred;
				continue;
			}
			runners.entries.Append( runner );
			continue;
		}
		if ( floorStation ) {
			if ( !haveFloorStations ) {
				common->Warning( "jkxQ3Convert: deferred JK2 floor station %d (missing asset bundle)", index );
				++deferred;
				continue;
			}
			const int expectedFields = 2 + int( entities.Find( index, "spawnflags" ) != NULL ) +
									   int( entities.Find( index, "count" ) != NULL ) +
									   int( entities.Find( index, "angle" ) != NULL );
			const int sourceFlags	 = int( flags );
			if ( ( sourceFlags & ~( 8 | 256 | 512 | 1024 ) ) != 0 || entities.Find( index, "origin" ) == NULL ||
				 entities.Entity( index )->pairCount != expectedFields ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) ) {
				common->Warning( "jkxQ3Convert: unsupported JK2 floor station fields on source entity %d", index );
				return false;
			}
			runner.floorStation		  = shieldStation ? MAP_FLOOR_STATION_SHIELD : MAP_FLOOR_STATION_AMMO;
			runner.floorStationCharge = int( count );
			runner.floorStationFlags  = sourceFlags;
			runners.entries.Append( runner );
			++floorStationCount;
			continue;
		}
		if ( goggles ) {
			constexpr int skillFlags = 256 | 512 | 1024;
			constexpr int suspended	 = 1;
			runner.pickupSuspended	 = ( int( flags ) & suspended ) != 0;
			if ( !hasRunnerOrigin || ( int( flags ) & ~( skillFlags | suspended ) ) != 0 ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) ||
				 fileSystem->ReadFile( "def/light_amp_goggles.def", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred JK2 light amp goggles %d (source fields or missing bundle)",
								 index );
				++deferred;
				continue;
			}
			runner.pickupKind	  = MAP_PICKUP_GOGGLES;
			runner.excludedSkills = ( int( flags ) & skillFlags ) >> 8;
			runners.entries.Append( runner );
			continue;
		}
		if ( smallShield || largeShield || bacta ) {
			const bool authoredFlags  = entities.Find( index, "spawnflags" ) != NULL;
			const int  expectedFields = 2 + ( pointName != NULL ? 1 : 0 ) +
										( entities.Find( index, "angle" ) != NULL ? 1 : 0 ) + ( authoredFlags ? 1 : 0 );
			if ( !( bacta ? haveBactaBundle : haveShieldBundle ) || entities.Find( index, "origin" ) == NULL ||
				 entities.Entity( index )->pairCount != expectedFields ||
				 ( authoredFlags && ( !bacta || flags != 1536 ) ) ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) ) {
				common->Warning( "jkxQ3Convert: deferred %s pickup %d (source fields or missing bundle)",
								 bacta ? "bacta" : "shield", index );
				continue;
			}
			runner.pickupKind =
				bacta ? MAP_PICKUP_BACTA : ( smallShield ? MAP_PICKUP_SHIELD_SMALL : MAP_PICKUP_SHIELD_LARGE );
			runner.excludedSkills = int( flags ) >> 8;
			runners.entries.Append( runner );
			if ( bacta ) {
				++bactaPickupCount;
			} else {
				++shieldPickupCount;
			}
			continue;
		}
		if ( breakableGenerator ) {
			const char *model = "models/jk2/post_generator.lwo";
			float		health;
			if ( !hasRunnerOrigin || flags != 0 || !entities.Scalar( index, "health", health, found ) || !found ||
				 health <= 0 || health > 1000000 || !entities.Scalar( index, "angle", runner.actorYaw, found ) ||
				 !entities.Vector( index, "mins", runner.scriptedModelBounds[ 0 ], found ) || !found ||
				 !entities.Vector( index, "maxs", runner.scriptedModelBounds[ 1 ], found ) || !found ||
				 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
				 fileSystem->ReadFile( model, NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred breakable generator %d (source fields or missing model)",
								 index );
				++deferred;
				continue;
			}
			for ( int axis = 0; axis < 3; ++axis ) {
				if ( runner.scriptedModelBounds[ 0 ][ axis ] >= runner.scriptedModelBounds[ 1 ][ axis ] ) {
					return false;
				}
			}
			runner.breakable				   = true;
			runner.breakableUsesAuthoredBounds = true;
			// The retail shutdown switch also releases JKX's powered generator protection.
			idStr::Copynz( runner.targetName, "generator_off", sizeof( runner.targetName ) );
			runner.breakableHealth			   = int( health );
			const char *wreck				   = "models/jk2/post_generator_wreck.lwo";
			if ( fileSystem->ReadFile( wreck, NULL ) > 0 ) {
				runner.breakableWreck = wreck;
			}
			idStr::Copynz( runner.breakableModel, model, sizeof( runner.breakableModel ) );
			runners.entries.Append( runner );
			++usableCount;
			continue;
		}
		if ( generatorModel ) {
			const char *model	 = "models/jk2/base_generator.lwo";
			float		endFrame = 0;
			float		yaw		 = 0;
			if ( flags != 1 || runner.scriptTargetName[ 0 ] == '\0' || runner.targetName[ 0 ] != '\0' ||
				 callback[ 0 ] != '\0' || entities.Find( index, "health" ) != NULL ||
				 entities.Find( index, "target" ) != NULL || !entities.Scalar( index, "endframe", endFrame, found ) ||
				 !found || endFrame != 1 || !entities.Scalar( index, "angle", yaw, found ) ||
				 ( yaw != 0 && yaw != 90 ) ||
				 !entities.Vector( index, "mins", runner.scriptedModelBounds[ 0 ], found ) || !found ||
				 !entities.Vector( index, "maxs", runner.scriptedModelBounds[ 1 ], found ) || !found ||
				 fileSystem->ReadFile( model, NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred generator model %d (missing asset or unsupported fields)",
								 index );
				++deferred;
				continue;
			}
			for ( int axis = 0; axis < 3; ++axis ) {
				if ( runner.scriptedModelBounds[ 0 ][ axis ] >= runner.scriptedModelBounds[ 1 ][ axis ] ) {
					return false;
				}
			}
			// Raven's authored collision box is world-aligned. Native clip bounds are model-local.
			if ( yaw == 90 ) {
				const float minX					 = runner.scriptedModelBounds[ 0 ][ 0 ];
				const float maxX					 = runner.scriptedModelBounds[ 1 ][ 0 ];
				runner.scriptedModelBounds[ 0 ][ 0 ] = runner.scriptedModelBounds[ 0 ][ 1 ];
				runner.scriptedModelBounds[ 1 ][ 0 ] = runner.scriptedModelBounds[ 1 ][ 1 ];
				runner.scriptedModelBounds[ 0 ][ 1 ] = -maxX;
				runner.scriptedModelBounds[ 1 ][ 1 ] = -minX;
			}
			runner.staticFrameModel = true;
			runner.staticFrameYaw	= yaw;
			runner.shaderEndFrame	= int( endFrame );
			idStr::Copynz( runner.scriptedModel, model, sizeof( runner.scriptedModel ) );
			runners.entries.Append( runner );
			++usableCount;
			continue;
		}
		if ( sourceExplodingCrate ) {
			const char *model	  = "models/jk2/base_bridge_crate.lwo";
			const char *fuelAlias = index == 171 ? "fuel_tank1" : "fuel_tank2";
			float		health	  = 0.0f;
			bool		hasHealth;
			if ( !hasRunnerOrigin || flags != 0 || runner.delay != 0 || runner.wait != 0 || callback[ 0 ] != '\0' ||
				 runner.scriptTargetName[ 0 ] != '\0' ||
				 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
				 !entities.Scalar( index, "health", health, hasHealth ) || health < 0.0f || health > 1000000.0f ||
				 health != float( int( health ) ) || !entities.Scalar( index, "angle", runner.actorYaw, found ) ||
				 entities.Find( index, "angles" ) != NULL || entities.Find( index, "target2" ) != NULL ||
				 ( bridgeCrate && ( runner.targetName[ 0 ] != '\0' || idStr::Icmp( runner.relayTarget, "t360" ) != 0 ||
									hasHealth ) ) ||
				 ( fuelCrate && ( strcmp( runner.targetName, fuelAlias ) != 0 || runner.relayTarget[ 0 ] != '\0' ||
								  !hasHealth || health != 0.0f || entities.Entity( index )->pairCount != 4 ) ) ||
				 entities.Find( index, "model" ) != NULL || entities.Find( index, "splashDamage" ) != NULL ||
				 entities.Find( index, "splashRadius" ) != NULL || fileSystem->ReadFile( model, NULL ) <= 0 ) {
				common->Warning(
					"jkxQ3Convert: deferred Kejim exploding crate %d (missing asset or unsupported source fields)",
					index );
				if ( fuelCrate && baseExitStem != NULL ) {
					return false;
				}
				continue;
			}
			campaignSoundContext_t sounds = { assets, sceneStem, runners.sounds };
			if ( !CollectCampaignSound( "sound/weapons/explosions/cargoexplode.wav", 0, ICARUS_SOUND_DEFAULT,
										runner.breakableSound, &sounds ) ) {
				common->Warning( "jkxQ3Convert: deferred Kejim exploding crate %d sound", index );
				if ( fuelCrate && baseExitStem != NULL ) {
					return false;
				}
				continue;
			}
			runner.breakable	   = true;
			runner.breakableHealth = hasHealth ? int( health ) : 40;
			idStr::Copynz( runner.breakableModel, model, sizeof( runner.breakableModel ) );
			runners.entries.Append( runner );
			++usableCount;
			continue;
		}
		if ( ceilingTurret ) {
			constexpr int		  turretStartOff = 1;
			constexpr int		  turretUpsideDown = 2;
			constexpr int		  turretNotEasy	 = 256;
			const int			  sourceFlags	 = int( flags );
			const entityString_t *team			 = entities.Find( index, "team" );
			const bool			  neutralTurret	 = team != NULL && entities.Equal( *team, "neutral" );
			float				  radius		 = 0;
			const bool			  supported =
				( sourceFlags & ~( turretStartOff | turretUpsideDown | turretNotEasy ) ) == 0 && count == 1 &&
				runner.wait == 0 && runner.delay == 0 && runner.scriptTargetName[ 0 ] == '\0' &&
				callback[ 0 ] == '\0' && hasRunnerOrigin && entities.Find( index, "target" ) == NULL &&
				entities.Find( index, "target2" ) == NULL &&
				( team == NULL || neutralTurret || entities.Equal( *team, "enemy" ) ) &&
				entities.Find( index, "dmg" ) == NULL && entities.Find( index, "health" ) == NULL &&
				entities.Find( index, "splashDamage" ) == NULL && entities.Find( index, "splashRadius" ) == NULL &&
				entities.Scalar( index, "angle", runner.emplacedYaw, found ) && runner.emplacedYaw >= 0 &&
				runner.emplacedYaw <= 360 && entities.Scalar( index, "radius", radius, found ) && radius >= 0;
			if ( !supported || fileSystem->ReadFile( "def/base_ceiling_turret.def", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred Kejim ceiling turret %d (source contract or asset bundle)",
								 index );
				continue;
			}
			runner.ceilingTurret = true;
			runner.ceilingTurretRadius	= radius > 0 ? radius : 512;
			runner.ceilingTurretNeutral = neutralTurret;
			runner.ceilingTurretInverted = ( sourceFlags & turretUpsideDown ) != 0;
			if ( runner.ceilingTurretInverted ) {
				runner.origin[ 2 ] -= 22.0f;
			}
			runner.inactive				= ( sourceFlags & turretStartOff ) != 0;
			runner.excludedSkills		= ( sourceFlags & turretNotEasy ) != 0 ? 1 : 0;
			runners.entries.Append( runner );
			continue;
		}
		if ( emplaced ) {
			if ( !checkedEmplacedTags ) {
				checkedEmplacedTags = true;
				haveEmplacedTags = ReadEmplacedTags( assets, available - entities.MemoryBytes( ), work, emplacedTags );
			}
			if ( !haveEmplacedTags || flags > 1 || callback[ 0 ] != '\0' || runner.delay != 0 || runner.wait != 0 ||
				 !entities.Scalar( index, "angle", runner.emplacedYaw, found ) ) {
				common->Warning(
					"jkxQ3Convert: deferred mounted gun %d (missing chair assets or unsupported source fields)",
					index );
				continue;
			}
			runner.emplacedGun = true;
			runner.emplacedAmmo			= int( count );
			runner.inactive	   = flags == 1;
			runner.emplacedSeat			= emplacedTags[ 0 ];
			runner.emplacedMuzzles[ 0 ] = emplacedTags[ 1 ];
			runner.emplacedMuzzles[ 1 ] = emplacedTags[ 2 ];
			runners.entries.Append( runner );
			continue;
		}
		if ( additionalKey != 0 ) {
			static const char *const doorTargets[]	  = { "keydoor2", "keydoor3", "keydoor4" };
			static const char *const spawnTargets[]	  = { "corridor_enemies", "lab_enemies", "explosion_victims" };
			static const char *const spawnScripts[]	  = { "common/crouchshoot", "kejim_base/ignore_attack",
														  "common/dead9" };
			const int				 slot			  = additionalKey - 2;
			const bool				 panel			  = index == 215 || index == 195 || index == 193;
			const entityString_t	*expectedTarget	  = entities.Find( index, panel ? "target" : "targetname" );
			const entityString_t	*spawnScript	  = entities.Find( index, "spawnscript" );
			if ( classname == NULL || !entities.Equal( *classname, panel ? "misc_security_panel" : "NPC_Imperial" ) ||
				 !hasRunnerOrigin || expectedTarget == NULL ||
				 !entities.Equal( *expectedTarget, panel ? doorTargets[ slot ] : spawnTargets[ slot ] ) ||
				 ( !panel && ( spawnScript == NULL || !entities.Equal( *spawnScript, spawnScripts[ slot ] ) ) ) ||
				 flags != ( panel ? 0 : 1 ) || runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
				 entities.Find( index, "target2" ) != NULL ||
				 fileSystem->ReadFile( "def/base_security.def", NULL ) <= 0 ||
				 fileSystem->ReadFile( "models/jk2/base_security_officer_crouch_idle.md5anim", NULL ) <= 0 ||
				 ( !panel && additionalKey == 2 &&
				   fileSystem->ReadFile( "models/jk2/base_security_officer_crouch_walk.md5anim", NULL ) <= 0 ) ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) ) {
				common->Warning(
					"jkxQ3Convert: deferred Base security key %d entity %d with unverified source fields or assets",
					additionalKey, index );
				continue;
			}
			runner.securityKey		 = additionalKey;
			runner.baseSecurityPanel = panel;
			if ( panel ) {
				idStr::Copynz( runner.relayTarget, doorTargets[ slot ], sizeof( runner.relayTarget ) );
			} else {
				runner.securityKeyRelease = additionalKey == 4;
				if ( runner.securityKeyRelease ) {
					idStr::Copynz( runner.sourceScript, spawnScripts[ slot ], sizeof( runner.sourceScript ) );
					common->Warning(
						"jkxQ3Convert: Base key %d acquisition gate retained; source actor script '%s' approximated",
						additionalKey, spawnScripts[ slot ] );
				} else {
					runner.actorKind		  = MAP_ACTOR_BASE_SECURITY_OFFICER;
					runner.actorInitialCrouch = additionalKey == 2;
					idStr::snPrintf( runner.sourceScript, sizeof( runner.sourceScript ), "scripts/%s.ibi",
									 spawnScripts[ slot ] );
				}
			}
			runners.entries.Append( runner );
			++baseSecurityCount;
			continue;
		}
		if ( tripMine ) {
			if ( fileSystem->ReadFile( "def/base_tripmine.def", NULL ) <= 0 ||
				 fileSystem->ReadFile( "models/jk2/base_tripmine.lwo", NULL ) <= 0 || ( int( flags ) & ~1 ) != 0 ||
				 runner.wait != 0 || callback[ 0 ] != '\0' || runner.scriptTargetName[ 0 ] != '\0' ||
				 entities.Find( index, "angles" ) != NULL || entities.Find( index, "target2" ) != NULL ||
				 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
				 !hasRunnerOrigin || !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ||
				 ( baseTripMine && ( flags != 0 || runner.delay != 2.0f || entities.Entity( index )->pairCount != 6 ||
									 runner.actorYaw != 360.0f ) ) ) {
				common->Warning( "jkxQ3Convert: deferred JK2 trip mine %d (missing bundle or unsupported fields)",
								 index );
				continue;
			}
			runner.tripMine		   = true;
			runner.tripMineStartOn = runner.targetName[ 0 ] == '\0' || ( int( flags ) & 1 ) != 0;
			haveBaseTripMine |= baseTripMine;
			runners.entries.Append( runner );
			continue;
		}
		if ( baseSecurityPanel || baseSecurityOfficer ) {
			const bool haveAssets = fileSystem->ReadFile( "def/base_security.def", NULL ) > 0;
			if ( !haveAssets || runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
				 runner.targetName[ 0 ] != '\0' || runner.scriptTargetName[ 0 ] != '\0' ||
				 entities.Find( index, "origin" ) == NULL ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) ) {
				common->Warning(
					"jkxQ3Convert: deferred Base security entity %d (missing asset bundle or unsupported fields)",
					index );
				continue;
			}
			if ( baseSecurityPanel ) {
				if ( flags != 0 ||
					 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
					 idStr::Icmp( runner.relayTarget, "keydoor1" ) != 0 || entities.Find( index, "target2" ) != NULL ) {
					common->Warning( "jkxQ3Convert: deferred Base key panel %d (unsupported flags or target)", index );
					continue;
				}
				runner.baseSecurityPanel = true;
			} else {
				const entityString_t *spawnScript = entities.Find( index, "spawnscript" );
				if ( flags != 1 || spawnScript == NULL || !entities.Equal( *spawnScript, "kejim_base/ambush_stand" ) ||
					 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
								  sizeof( runner.scriptTargetName ) ) ) {
					common->Warning( "jkxQ3Convert: deferred Base security officer %d (unsupported source fields)",
									 index );
					continue;
				}
				runner.actorKind = MAP_ACTOR_BASE_SECURITY_OFFICER;
				idStr::Copynz( runner.sourceScript, "scripts/kejim_base/ambush_stand.ibi",
							   sizeof( runner.sourceScript ) );
			}
			runners.entries.Append( runner );
			++baseSecurityCount;
			continue;
		}
		if ( postMouse ) {
			bool		bound = false;
			const char *path  = "scripts/kejim_post/move_mouse.ibi";
			const char *stem  = "post_mouse_move";
			if ( !hasRunnerOrigin || flags != 0 || count != 1 || runner.delay != 0 || runner.wait != 0 ||
				 !MatchPostDeathDonorField( entities, index, "spawnscript", "move_mouse", true ) ||
				 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
							  sizeof( runner.scriptTargetName ) ) ||
				 runner.scriptTargetName[ 0 ] == '\0' || !entities.Scalar( index, "angle", runner.actorYaw, found ) ||
				 !BindEncounterActorScript( assets, path, stem, bound, bytes, translated, work, runners ) ) {
				common->Warning( "jkxQ3Convert: cannot export Post mouse %d for target %s", index, runner.targetName );
				return false;
			}
			idStr::Copynz( runner.sourceScript, path, sizeof( runner.sourceScript ) );
			idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s", stem );
			runner.mouseSpawner = true;
			runners.entries.Append( runner );
			++mouseSpawnerCount;
			continue;
		}
		if ( mouseSpawner ) {
			const entityString_t *spawn		  = entities.Find( index, "spawnscript" );
			const entityString_t *deathTarget = entities.Find( index, "NPC_target" );
			if ( count != -1 || flags != 0 || runner.delay != 0 || runner.wait != 0 || callback[ 0 ] != '\0' ||
				 strcmp( runner.targetName, "nextmouse" ) != 0 || runner.scriptTargetName[ 0 ] != '\0' ||
				 entities.Find( index, "origin" ) == NULL || spawn == NULL ||
				 !entities.Equal( *spawn, "kejim_base/mouse_spawn" ) || deathTarget == NULL ||
				 !entities.Equal( *deathTarget, runner.targetName ) ||
				 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
							  sizeof( runner.scriptTargetName ) ) ||
				 strcmp( runner.scriptTargetName, "mouse" ) != 0 ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ||
				 fileSystem->ReadFile( "def/base_mouse.def", NULL ) <= 0 ||
				 fileSystem->ReadFile( "models/jk2/base_mouse.lwo", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred Base mouse spawner %d (source contract or asset bundle)",
								 index );
				continue;
			}
			idStr::Copynz( runner.sourceScript, "scripts/kejim_base/mouse_spawn.ibi", sizeof( runner.sourceScript ) );
			assetReference_t	reference;
			icarusView_t		view;
			icarusTranslation_t result = { };
			translated.Clear( false );
			if ( !assets.Find( runner.sourceScript, reference ) || !assets.Read( reference, bytes, 1024 ) ||
				 !view.Open( bytes.Ptr( ), bytes.Num( ) ) || view.Count( ) != 4 ||
				 !WriteIcarusScript( view, "base_mouse_spawn", &translated, result ) ) {
				common->Warning( "jkxQ3Convert: deferred Base mouse spawn script (opcode %u at byte %d)", result.opcode,
								 result.offset );
				continue;
			}
			const uint64_t scriptWork = uint64_t( bytes.Num( ) ) * 3;
			const int	   length	  = translated.Length( );
			if ( scriptWork > work || length > RUNNER_SCRIPT_LIMIT - runners.script.Length( ) ||
				 runners.script.Write( translated.GetDataPtr( ), length ) != length ) {
				return false;
			}
			work -= scriptWork;
			runner.mouseSpawner = true;
			runners.entries.Append( runner );
			++mouseSpawnerCount;
			continue;
		}
		if ( probeDroid ) {
			const bool	patrol = index == 1534;
			const bool	squad  = index == 213 || index == 998;
			const bool	radar  = index == 399 || index == 600 || index == 601;
			const char *alias  = patrol ? "alert_security1" : ( squad ? "spawn_squad12" : "spawn_radar_probes" );
			if ( !( patrol || squad || radar ) || !IsKejimPostExit( entities ) || flags != 0 ||
				 idStr::Icmp( runner.targetName, alias ) != 0 || entities.Find( index, "origin" ) == NULL ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) || found != ( patrol || squad ) ||
				 entities.Entity( index )->pairCount != ( patrol ? 8 : ( squad ? 4 : 3 ) ) ) {
				common->Warning( "jkxQ3Convert: deferred unsupported JK2 probe %d", index );
				++deferred;
				continue;
			}
			if ( fileSystem->ReadFile( "def/probe_runtime.def", NULL ) <= 0 ||
				 fileSystem->ReadFile( "def/probe_model.def", NULL ) <= 0 ||
				 fileSystem->ReadFile( "def/e11_effects.def", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred Post probe %d (missing runtime or media)", index );
				++deferred;
				continue;
			}
			if ( patrol ) {
				if ( !MatchPostDeathDonorField( entities, index, "spawnscript", "probe_go2", true ) ||
					 !MatchPostDeathDonorField( entities, index, "parm1", "probe_patrol1" ) ||
					 !MatchPostDeathDonorField( entities, index, "parm2", "probe_patrol2" ) ||
					 !MatchPostDeathDonorField( entities, index, "parm3", "0" ) ) {
					common->Warning( "jkxQ3Convert: cannot export Post probe %d (patrol contract)", index );
					return false;
				}
				const char *path = "scripts/kejim_post/probe_go2.ibi";
				const char *stem = "post_probe_patrol";
				if ( !BindEncounterActorScript( assets, path, stem, probePatrolBound, bytes, translated, work,
												runners ) ) {
					return false;
				}
				idStr::Copynz( runner.sourceScript, path, sizeof( runner.sourceScript ) );
				idStr::Copynz( runner.actorSpawnFunction, "icarus_post_probe_patrol",
							   sizeof( runner.actorSpawnFunction ) );
				idStr::Copynz( runner.actorNavParameter, "probe_patrol1", sizeof( runner.actorNavParameter ) );
				idStr::Copynz( runner.actorSecondNavParameter, "probe_patrol2",
							   sizeof( runner.actorSecondNavParameter ) );
				idStr::Copynz( runner.actorThirdNavParameter, "0", sizeof( runner.actorThirdNavParameter ) );
			}
			idStr::Copynz( runner.actorSpawnDef, "probe", sizeof( runner.actorSpawnDef ) );
			runner.actorSpawnCombat = true;
			runners.entries.Append( runner );
			continue;
		}
		if ( gonk ) {
			if ( fileSystem->ReadFile( "def/gonk_model.def", NULL ) <= 0 ||
				 fileSystem->ReadFile( "sound/gonk.sndshd", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred Post Gonk %d (missing asset bundle)", index );
				continue;
			}
			float delayMilliseconds;
			if ( count != 1 || flags != 0 || runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
				 entities.Find( index, "origin" ) == NULL || entities.Entity( index )->pairCount != 8 ||
				 strcmp( runner.targetName, "spawn_squad8" ) != 0 ||
				 !MatchPostDeathDonorField( entities, index, "spawnscript", "3_point_patrol_loop", true ) ||
				 !MatchPostDeathDonorField( entities, index, "parm1", "gonk_patrol1" ) ||
				 !MatchPostDeathDonorField( entities, index, "parm2", "gonk_patrol2" ) ||
				 !MatchPostDeathDonorField( entities, index, "parm3", "gonk_patrol3" ) ||
				 !entities.Scalar( index, "parm4", delayMilliseconds, found ) || !found || delayMilliseconds <= 0 ||
				 delayMilliseconds > 60000 ) {
				common->Warning( "jkxQ3Convert: cannot export Post Gonk %d (source contract)", index );
				return false;
			}
			bool bound = false;
			idStr::Copynz( runner.sourceScript, "scripts/kejim_post/3_point_patrol_loop.ibi",
						   sizeof( runner.sourceScript ) );
			if ( !BindEncounterActorScript( assets, runner.sourceScript, "post_gonk_patrol", bound, bytes, translated,
											work, runners, NULL, true ) ) {
				return false;
			}
			idStr::Copynz( runner.actorSpawnFunction, "icarus_post_gonk_patrol", sizeof( runner.actorSpawnFunction ) );
			idStr::Copynz( runner.actorSpawnDef, "gonk", sizeof( runner.actorSpawnDef ) );
			idStr::Copynz( runner.actorNavParameter, "gonk_patrol1", sizeof( runner.actorNavParameter ) );
			idStr::Copynz( runner.actorSecondNavParameter, "gonk_patrol2", sizeof( runner.actorSecondNavParameter ) );
			idStr::Copynz( runner.actorThirdNavParameter, "gonk_patrol3", sizeof( runner.actorThirdNavParameter ) );
			runner.actorSpawnCombat	 = true;
			runner.actorSpawnPatrol	 = true;
			runner.numericParmCount	 = 4;
			runner.numericParms[ 3 ] = delayMilliseconds;
			runners.entries.Append( runner );
			continue;
		}
		if ( interrogator ) {
			const entityString_t *spawn = entities.Find( index, "spawnscript" );
			if ( ( index != 217 && index != 1017 ) || pointName == NULL ||
				 !entities.Equal( *pointName, "interrogators" ) || spawn == NULL ||
				 !entities.Equal( *spawn, "common/madatkyle" ) || entities.Entity( index )->pairCount != 5 ||
				 flags != 0 || entities.Find( index, "origin" ) == NULL ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ) {
				common->Warning( "jkxQ3Convert: deferred unsupported JK2 interrogator %d", index );
				++deferred;
				continue;
			}
			if ( fileSystem->ReadFile( "def/interrogator_runtime.def", NULL ) <= 0 ||
				 fileSystem->ReadFile( "def/interrogator_model.def", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred Base interrogator %d (missing runtime or media)", index );
				++deferred;
				continue;
			}
			if ( !BindEncounterActorScript(
					 assets, encounterActorPaths[ attackKyleScript ], encounterActorStems[ attackKyleScript ],
					 encounterActorScriptsBound[ attackKyleScript ], bytes, translated, work, runners ) ) {
				return false;
			}
			idStr::Copynz( runner.actorSpawnDef, "interrogator", sizeof( runner.actorSpawnDef ) );
			idStr::Copynz( runner.sourceScript, encounterActorPaths[ attackKyleScript ],
						   sizeof( runner.sourceScript ) );
			idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s",
							 encounterActorStems[ attackKyleScript ] );
			runner.actorSpawnCombat = true;
			runners.entries.Append( runner );
			continue;
		}
		if ( sentry ) {
			if ( fileSystem->ReadFile( "def/sentry_model.def", NULL ) <= 0 ||
				 fileSystem->ReadFile( "models/jk2/sentry.md5mesh", NULL ) <= 0 ||
				 fileSystem->ReadFile( "sound/sentry.sndshd", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred Base sentry %d (missing model or sound bundle)", index );
				continue;
			}
			const int expectedFlags = index == 1564 ? 256 : ( index == 1565 ? 768 : 0 );
			if ( count != 1 || flags != expectedFlags || runner.wait != 0 || runner.delay != 0 ||
				 callback[ 0 ] != '\0' || entities.Entity( index )->pairCount != ( expectedFlags != 0 ? 5 : 4 ) ||
				 entities.Find( index, "origin" ) == NULL ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ) {
				common->Warning( "jkxQ3Convert: deferred Base sentry %d (unsupported source fields)", index );
				continue;
			}
			idStr::Copynz( runner.actorSpawnDef, "sentry", sizeof( runner.actorSpawnDef ) );
			runner.actorSpawnCombat = true;
			runner.excludedSkills	= expectedFlags >> 8;
			runners.entries.Append( runner );
			++sentryCount;
			continue;
		}
		if ( shuttleGuard || baseAmbushGuard || crystalGuard || cutterGuard || fieldRunner || turretRunner ||
			 podGuard || coolantGuard || catwalkGuard || elevatorGuard || deathDonor != NULL || walkwayTrooper ||
			 towerWave || upperGuard || warehouseGuard || generatorGuard || postSquad || monitorGuard || rescueGuard ||
			 boothPatrol || boothOfficer || labMiner || coreTroop != NULL || alarmExtra ) {
			if ( !checkedGuardAssets ) {
				haveGuardAssets	   = fileSystem->ReadFile( "def/shuttle_guards.def", NULL ) > 0 &&
									 fileSystem->ReadFile( "models/jk2/stormtrooper.md5mesh", NULL ) > 0;
				checkedGuardAssets = true;
			}
			if ( boothOfficer ) {
				const entityString_t *spawn	  = entities.Find( index, "spawnscript" );
				const entityString_t *anger	  = entities.Find( index, "angerscript" );
				const entityString_t *message = entities.Find( index, "message" );
				if ( !haveGuardAssets || fileSystem->ReadFile( "def/post_booth.def", NULL ) <= 0 || flags != 1 ||
					 count != 1 || runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
					 entities.Find( index, "origin" ) == NULL || entities.Entity( index )->pairCount != 9 ||
					 spawn == NULL || anger == NULL || message == NULL || !entities.Equal( *message, "goodie" ) ||
					 !entities.Equal( *spawn, "kejim_post/imp_spawn1" ) ||
					 !entities.Equal( *anger, "kejim_post/anger_booth" ) ||
					 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
								  sizeof( runner.scriptTargetName ) ) ||
					 strcmp( runner.scriptTargetName, "imp_booth1" ) != 0 ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ) {
					common->Warning( "jkxQ3Convert: deferred Post booth officer %d (source contract or assets)",
									 index );
					continue;
				}
				if ( !BindEncounterActorScript( assets, "scripts/kejim_post/imp_spawn1.ibi", "post_booth_officer",
												boothOfficerBound, bytes, translated, work, runners ) ||
					 !BindEncounterActorScript( assets, "scripts/kejim_post/anger_booth.ibi", "post_booth_anger",
												boothAngerBound, bytes, translated, work, runners ) ) {
					return false;
				}
				idStr::Copynz( runner.sourceScript, "scripts/kejim_post/imp_spawn1.ibi",
							   sizeof( runner.sourceScript ) );
				idStr::Copynz( runner.actorSpawnFunction, "icarus_post_booth_officer",
							   sizeof( runner.actorSpawnFunction ) );
				idStr::Copynz( runner.actorAngerFunction, "icarus_post_booth_anger",
							   sizeof( runner.actorAngerFunction ) );
				idStr::Copynz( runner.actorSpawnDef, "post_booth_officer", sizeof( runner.actorSpawnDef ) );
				runner.actorSpawnCombat = true;
				runners.entries.Append( runner );
				continue;
			}
			if ( boothPatrol ) {
				const entityString_t *spawn = entities.Find( index, "spawnscript" );
				const entityString_t *anger = entities.Find( index, "angerscript" );
				if ( !haveGuardAssets || flags != 0 || count != 1 || runner.wait != 0 || runner.delay != 0 ||
					 callback[ 0 ] != '\0' || entities.Find( index, "origin" ) == NULL ||
					 entities.Entity( index )->pairCount != 7 || spawn == NULL || anger == NULL ||
					 !entities.Equal( *spawn, "kejim_post/all_clear" ) ||
					 !entities.Equal( *anger, "kejim_post/anger_booth" ) || guardTarget == NULL ||
					 !entities.Equal( *guardTarget, "hall_patrol1" ) ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ) {
					common->Warning( "jkxQ3Convert: deferred Post booth patrol %d (source contract or assets)", index );
					continue;
				}
				campaignSoundContext_t sounds = { assets, sceneStem, runners.sounds };
				if ( !BindEncounterActorScript( assets, "scripts/kejim_post/all_clear.ibi", "post_booth_patrol",
												boothPatrolBound, bytes, translated, work, runners, &sounds ) ||
					 !BindEncounterActorScript( assets, "scripts/kejim_post/anger_booth.ibi", "post_booth_anger",
												boothAngerBound, bytes, translated, work, runners ) ) {
					return false;
				}
				idStr::Copynz( runner.scriptTargetName, "hall_patrol1", sizeof( runner.scriptTargetName ) );
				idStr::Copynz( runner.sourceScript, "scripts/kejim_post/all_clear.ibi", sizeof( runner.sourceScript ) );
				idStr::Copynz( runner.actorSpawnFunction, "icarus_post_booth_patrol",
							   sizeof( runner.actorSpawnFunction ) );
				idStr::Copynz( runner.actorAngerFunction, "icarus_post_booth_anger",
							   sizeof( runner.actorAngerFunction ) );
				idStr::Copynz( runner.actorSpawnDef, "stormtrooper", sizeof( runner.actorSpawnDef ) );
				runner.actorSpawnCombat = true;
				runners.entries.Append( runner );
				continue;
			}
			if ( rescueGuard ) {
				if ( !haveGuardAssets ) {
					common->Warning( "jkxQ3Convert: deferred Post rescue guard %d (missing guard assets)", index );
					continue;
				}
				const bool			  ignored	  = index == 949;
				const char			 *script	  = ignored ? "kejim_post/spawn_ignore_me" : "kejim_post/spawn_st_jan";
				const entityString_t *spawn		  = entities.Find( index, "spawnscript" );
				const entityString_t *deathTarget = entities.Find( index, "NPC_target" );
				if ( flags != 0 || runner.wait != 0 || runner.delay != 0 || count != 1 || callback[ 0 ] != '\0' ||
					 entities.Entity( index )->pairCount != 6 || spawn == NULL || !entities.Equal( *spawn, script ) ||
					 !hasRunnerOrigin || !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ||
					 runner.actorYaw != 225.0f ||
					 ( ignored ? guardTarget == NULL || !entities.Equal( *guardTarget, "troop_death1" ) ||
									 deathTarget != NULL
							   : guardTarget != NULL || deathTarget == NULL ||
									 !entities.Equal( *deathTarget, "jan_st_counter" ) ) ) {
					common->Warning( "jkxQ3Convert: cannot export Post rescue guard %d (source contract)", index );
					return false;
				}
				const char *path =
					ignored ? "scripts/kejim_post/spawn_ignore_me.ibi" : "scripts/kejim_post/spawn_st_jan.ibi";
				const char *stem  = ignored ? "post_rescue_ignore" : "post_rescue_attack";
				bool	   &bound = ignored ? rescueIgnoreBound : rescueAttackBound;
				if ( !BindEncounterActorScript( assets, path, stem, bound, bytes, translated, work, runners ) ) {
					return false;
				}
				if ( ignored ) {
					idStr::Copynz( runner.scriptTargetName, "troop_death1", sizeof( runner.scriptTargetName ) );
				}
				// jan_st_counter is absent in the installed retail Post entity lump.
				idStr::Copynz( runner.actorSpawnDef, "stormtrooper", sizeof( runner.actorSpawnDef ) );
				idStr::Copynz( runner.sourceScript, path, sizeof( runner.sourceScript ) );
				idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s", stem );
				runner.actorSpawnCombat = true;
				runners.entries.Append( runner );
				continue;
			}
			if ( monitorGuard ) {
				if ( !haveGuardAssets || fileSystem->ReadFile( "def/base_security.def", NULL ) <= 0 ||
					 fileSystem->ReadFile( "models/jk2/base_security_officer.md5mesh", NULL ) <= 0 ) {
					common->Warning( "jkxQ3Convert: deferred Post monitor guard %d (missing guard or officer assets)",
									 index );
					continue;
				}
				const int difficultyShift = 8;
				const int expectedExclusions =
					index >= 881 && index <= 883 ? 0 : ( index == 1738 || monitorOfficer ? 1 : 3 );
				// The officer's low bit selects the E-11 Imperial officer. The high bits exclude skills.
				const int expectedFlags = ( expectedExclusions << difficultyShift ) | ( monitorOfficer ? 1 : 0 );
				if ( flags != expectedFlags || runner.wait != 0 || runner.delay != 0 || count != 1 ||
					 callback[ 0 ] != '\0' || entities.Find( index, "origin" ) == NULL ||
					 entities.Entity( index )->pairCount != ( expectedFlags == 0 ? 4 : 5 ) ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ) {
					common->Warning( "jkxQ3Convert: cannot export Post monitor guard %d (source contract)", index );
					return false;
				}
				idStr::Copynz( runner.actorSpawnDef, monitorOfficer ? "base_security_officer" : "stormtrooper",
							   sizeof( runner.actorSpawnDef ) );
				runner.actorSpawnCombat = true;
				runner.excludedSkills	= expectedExclusions;
				runners.entries.Append( runner );
				continue;
			}
			if ( deathDonor != NULL ) {
				if ( !haveGuardAssets || fileSystem->ReadFile( "def/default_imperial.def", NULL ) <= 0 ||
					 fileSystem->ReadFile( "models/jk2/cinematic2_imperial.md5mesh", NULL ) <= 0 ) {
					common->Warning(
						"jkxQ3Convert: deferred Post st_death donor %d (missing guard or default Imperial assets)",
						index );
					continue;
				}
				const postDeathDonor_t &source	 = *deathDonor;
				const bool				imperial = index == 350;
				const bool				patrol	 = source.firstGoal[ 0 ] != '\0';
				const int expectedPairCount		 = 5 + ( source.target[ 0 ] != '\0' ) + ( source.spawn[ 0 ] != '\0' ) +
												   ( source.anger[ 0 ] != '\0' ) + ( patrol ? 3 : 0 );
				float	  patrolDelay			 = 0.0f;
				if ( classname == NULL ||
					 !entities.Equal( *classname, imperial ? "NPC_Imperial" : "NPC_Stormtrooper" ) || flags != 0 ||
					 count != 1 || runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
					 runner.scriptTargetName[ 0 ] != '\0' || entities.Entity( index )->pairCount != expectedPairCount ||
					 strcmp( runner.targetName, source.target ) != 0 || !hasRunnerOrigin ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ||
					 runner.actorYaw != source.yaw ||
					 !MatchPostDeathDonorField( entities, index, "NPC_targetname", source.alias ) ||
					 !MatchPostDeathDonorField( entities, index, "spawnscript", source.spawn, true ) ||
					 !MatchPostDeathDonorField( entities, index, "angerscript", source.anger, true ) ||
					 !MatchPostDeathDonorField( entities, index, "parm1", source.firstGoal ) ||
					 !MatchPostDeathDonorField( entities, index, "parm2", source.secondGoal ) ||
					 !entities.Scalar( index, "parm3", patrolDelay, found ) || found != patrol ||
					 ( patrol && patrolDelay != float( source.delayMilliseconds ) ) ) {
					common->Warning( "jkxQ3Convert: cannot export Post st_death donor %d (source contract)", index );
					return false;
				}
				if ( source.spawn[ 0 ] != '\0' ) {
					const char *stem  = patrol ? "post_death_patrol" : "post_death_nearest";
					bool	   &bound = patrol ? donorPatrolBound : donorNearestBound;
					idStr::snPrintf( runner.sourceScript, sizeof( runner.sourceScript ), "scripts/kejim_post/%s.ibi",
									 source.spawn );
					if ( !BindEncounterActorScript( assets, runner.sourceScript, stem, bound, bytes, translated, work,
													runners, NULL, patrol ) ) {
						return false;
					}
					idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s",
									 stem );
				}
				if ( source.anger[ 0 ] != '\0' ) {
					const char *stem = imperial ? "post_death_inspect"
												: ( index == 784 ? "post_death_attack_kyle" : "post_death_attack_jan" );
					bool	   &bound =
						imperial ? donorInspectBound : ( index == 784 ? donorAttackKyleBound : donorAttackJanBound );
					const idStr path = idStr( "scripts/kejim_post/" ) + source.anger + ".ibi";
					if ( !BindEncounterActorScript( assets, path.c_str( ), stem, bound, bytes, translated, work,
													runners ) ) {
						return false;
					}
					idStr::snPrintf( runner.actorAngerFunction, sizeof( runner.actorAngerFunction ), "icarus_%s",
									 stem );
				}
				if ( patrol ) {
					runner.actorSpawnPatrol = true;
					idStr::Copynz( runner.actorNavParameter, source.firstGoal, sizeof( runner.actorNavParameter ) );
					idStr::Copynz( runner.actorSecondNavParameter, source.secondGoal,
								   sizeof( runner.actorSecondNavParameter ) );
					runner.numericParmCount	 = 3;
					runner.numericParms[ 2 ] = source.delayMilliseconds;
				}
				idStr::Copynz( runner.scriptTargetName, source.alias, sizeof( runner.scriptTargetName ) );
				idStr::Copynz( runner.relayTarget, "st_death", sizeof( runner.relayTarget ) );
				idStr::Copynz( runner.actorSpawnDef, imperial ? "default_imperial" : "stormtrooper",
							   sizeof( runner.actorSpawnDef ) );
				runner.actorSpawnOnStart = source.target[ 0 ] == '\0';
				runner.actorSpawnCombat	 = true;
				runners.entries.Append( runner );
				continue;
			}
			if ( alarmExtra ) {
				const bool	officer = imperial;
				const char *source	= officer ? "console" : "2_point_patrol";
				const char *stem	= officer ? "post_alarm_extra_console" : "post_alarm_extra_patrol";
				bool	   &bound	= officer ? postAlarmConsoleBound : postAlarmPatrolBound;
				float		patrolDelay;
				if ( !haveGuardAssets || !hasRunnerOrigin || flags != ( officer ? 1 : 0 ) || count != 1 ||
					 runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
					 entities.Entity( index )->pairCount != ( officer ? 9 : 11 ) ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ||
					 !MatchPostDeathDonorField( entities, index, "spawnscript", source, true ) ||
					 !MatchPostDeathDonorField( entities, index, "angerscript", "alert_security", true ) ||
					 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
								  sizeof( runner.scriptTargetName ) ) ||
					 runner.scriptTargetName[ 0 ] == '\0' ||
					 !RunnerText( entities, index, "parm5", runner.actorFifthNavParameter,
								  sizeof( runner.actorFifthNavParameter ) ) ||
					 runner.actorFifthNavParameter[ 0 ] == '\0' ||
					 ( officer && fileSystem->ReadFile( "def/base_security.def", NULL ) <= 0 ) ||
					 ( !officer &&
					   ( !RunnerText( entities, index, "parm1", runner.actorNavParameter,
									  sizeof( runner.actorNavParameter ) ) ||
						 !RunnerText( entities, index, "parm2", runner.actorSecondNavParameter,
									  sizeof( runner.actorSecondNavParameter ) ) ||
						 runner.actorNavParameter[ 0 ] == '\0' || runner.actorSecondNavParameter[ 0 ] == '\0' ||
						 !entities.Scalar( index, "parm3", patrolDelay, found ) || !found || patrolDelay < 0 ||
						 patrolDelay > 600000 || patrolDelay != float( int( patrolDelay ) ) ) ) ) {
					common->Warning( "jkxQ3Convert: cannot export Post alternate alarm actor %d", index );
					return false;
				}
				idStr::snPrintf( runner.sourceScript, sizeof( runner.sourceScript ), "scripts/kejim_post/%s.ibi",
								 source );
				if ( !BindEncounterActorScript( assets, runner.sourceScript, stem, bound, bytes, translated, work,
												runners, NULL, !officer ) ||
					 !BindEncounterActorScript( assets, "scripts/kejim_post/alert_security.ibi",
												"post_alarm_extra_anger", postAlarmGuardAngerBound, bytes, translated,
												work, runners ) ) {
					return false;
				}
				idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s", stem );
				idStr::Copynz( runner.actorAngerFunction, "icarus_post_alarm_extra_anger",
							   sizeof( runner.actorAngerFunction ) );
				idStr::Copynz( runner.actorSpawnDef, officer ? "base_security_officer" : "stormtrooper",
							   sizeof( runner.actorSpawnDef ) );
				if ( !officer ) {
					runner.numericParmCount	 = 3;
					runner.numericParms[ 2 ] = int( patrolDelay );
				}
				runner.actorSpawnCombat		  = true;
				runner.actorSpawnPatrol		  = !officer;
				runner.actorSpawnRemovalAlias = true;
				runners.entries.Append( runner );
				continue;
			}
			if ( coreTroop != NULL ) {
				const postCoreTroop_t &source	   = *coreTroop;
				const bool			   officer	   = source.secondGoal != NULL;
				const char			  *spawnScript = officer ? "generic_go2" : "generic_go";
				const int			   pairCount   = officer ? 10 : ( source.flags != 0 ? 8 : 7 );
				const int			   delaySlot   = officer ? 2 : 1;
				float				   patrolDelay;
				if ( !haveGuardAssets || classname == NULL ||
					 !entities.Equal( *classname, officer ? "NPC_Imperial" : "NPC_Stormtrooper" ) ||
					 flags != source.flags || count != 1 || runner.wait != 0 || runner.delay != 0 ||
					 callback[ 0 ] != '\0' || runner.scriptTargetName[ 0 ] != '\0' ||
					 entities.Entity( index )->pairCount != pairCount || !hasRunnerOrigin ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ||
					 !MatchPostDeathDonorField( entities, index, "spawnscript", spawnScript, true ) ||
					 !MatchPostDeathDonorField( entities, index, "message", officer ? "goodie" : "" ) ||
					 !MatchPostDeathDonorField( entities, index, "parm1", source.firstGoal ) ||
					 ( officer && !MatchPostDeathDonorField( entities, index, "parm2", source.secondGoal ) ) ||
					 !entities.Scalar( index, officer ? "parm3" : "parm2", patrolDelay, found ) || !found ||
					 patrolDelay != float( source.delayMilliseconds ) ) {
					common->Warning(
						"jkxQ3Convert: cannot export Post core reinforcement %d (source contract or assets)", index );
					return false;
				}
				if ( officer && ( fileSystem->ReadFile( "def/post_booth.def", NULL ) <= 0 ||
								  fileSystem->ReadFile( "def/base_security.def", NULL ) <= 0 ||
								  fileSystem->ReadFile( "models/jk2/base_security_officer.md5mesh", NULL ) <= 0 ) ) {
					common->Warning(
						"jkxQ3Convert: Post core officer 181 needs the E-11 officer and supply key bundle" );
					return false;
				}
				const char *stem  = officer ? "post_core_officer" : "post_core_trooper";
				bool	   &bound = officer ? postCoreOfficerBound : postCoreTrooperBound;
				idStr::snPrintf( runner.sourceScript, sizeof( runner.sourceScript ), "scripts/kejim_post/%s.ibi",
								 spawnScript );
				if ( !BindEncounterActorScript( assets, runner.sourceScript, stem, bound, bytes, translated, work,
												runners ) ) {
					return false;
				}
				idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s", stem );
				idStr::Copynz( runner.actorSpawnDef, officer ? "post_booth_officer" : "stormtrooper",
							   sizeof( runner.actorSpawnDef ) );
				idStr::Copynz( runner.actorNavParameter, source.firstGoal, sizeof( runner.actorNavParameter ) );
				if ( officer ) {
					idStr::Copynz( runner.actorSecondNavParameter, source.secondGoal,
								   sizeof( runner.actorSecondNavParameter ) );
				}
				runner.numericParmCount			 = delaySlot + 1;
				runner.numericParms[ delaySlot ] = source.delayMilliseconds;
				runner.excludedSkills			 = source.flags >> 8;
				runner.actorSpawnCombat			 = true;
				runners.entries.Append( runner );
				continue;
			}
			if ( walkwayTrooper ) {
				const bool	fuelTrooper = index == 180;
				const char *alias		= fuelTrooper ? "fuel_dead" : "ww1_troop1";
				const char *scriptName	= fuelTrooper ? "stand_shoot_silent" : "stand_shoot_burst_silent";
				const char *stem		= fuelTrooper ? "post_walkway_fuel_trooper" : "post_walkway_trooper";
				float		aim			= 0.0f;
				if ( !haveGuardAssets || flags != 0 || count != 1 || runner.wait != 0 || runner.delay != 0 ||
					 callback[ 0 ] != '\0' || runner.scriptTargetName[ 0 ] != '\0' ||
					 entities.Entity( index )->pairCount != ( fuelTrooper ? 6 : 7 ) || !hasRunnerOrigin ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ||
					 runner.actorYaw != ( fuelTrooper ? 360 : 315 ) || !entities.Scalar( index, "parm1", aim, found ) ||
					 found == fuelTrooper || aim != ( fuelTrooper ? 0 : 5 ) ||
					 !MatchPostDeathDonorField( entities, index, "NPC_targetname", alias ) ||
					 !MatchPostDeathDonorField( entities, index, "spawnscript", scriptName, true ) ) {
					common->Warning( "jkxQ3Convert: cannot export Post walkway trooper %d (source contract or assets)",
									 index );
					return false;
				}
				bool bound = false;
				idStr::snPrintf( runner.sourceScript, sizeof( runner.sourceScript ), "scripts/kejim_post/%s.ibi",
								 scriptName );
				if ( !BindEncounterActorScript( assets, runner.sourceScript, stem, bound, bytes, translated, work,
												runners ) ) {
					return false;
				}
				idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s", stem );
				idStr::Copynz( runner.actorSpawnDef, "stormtrooper", sizeof( runner.actorSpawnDef ) );
				idStr::Copynz( runner.scriptTargetName, alias, sizeof( runner.scriptTargetName ) );
				if ( !fuelTrooper ) {
					runner.numericParmCount	 = 1;
					runner.numericParms[ 0 ] = int( aim );
				}
				runner.actorSpawnCombat		  = true;
				runner.actorSpawnRemovalAlias = true;
				runners.entries.Append( runner );
				continue;
			}
			if ( towerWave ) {
				const bool	officer			 = index == 137;
				const float expectedYaw		 = officer ? 200.0f : 90.0f;
				const char *spawnScript		 = officer ? "stand_shoot_silent" : "generic_go2_silent";
				const char *secondGoal		 = index == 788 ? "investigate_bigdoor2" : "investigate_bigdoor";
				const int	waitMilliseconds = index == 787 ? 2000 : ( index == 788 ? 1000 : 0 );
				float		wait			 = 0.0f;
				if ( !haveGuardAssets || classname == NULL ||
					 !entities.Equal( *classname, officer ? "NPC_Imperial" : "NPC_Stormtrooper" ) ||
					 flags != ( officer ? 1 : 0 ) || count != 1 || runner.wait != 0 || runner.delay != 0 ||
					 callback[ 0 ] != '\0' || runner.scriptTargetName[ 0 ] != '\0' ||
					 entities.Entity( index )->pairCount != ( officer ? 7 : 8 ) || !hasRunnerOrigin ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ||
					 runner.actorYaw != expectedYaw ||
					 !MatchPostDeathDonorField( entities, index, "spawnscript", spawnScript, true ) ||
					 !MatchPostDeathDonorField( entities, index, "message", officer ? "goodie" : "" ) ||
					 !MatchPostDeathDonorField( entities, index, "parm1", officer ? "" : "st_patrol12" ) ||
					 !MatchPostDeathDonorField( entities, index, "parm2", officer ? "" : secondGoal ) ||
					 !entities.Scalar( index, "parm3", wait, found ) || found == officer ||
					 ( !officer && wait != float( waitMilliseconds ) ) ) {
					common->Warning(
						"jkxQ3Convert: cannot export Post tower reinforcement %d (source contract or guard assets)",
						index );
					return false;
				}
				if ( officer && ( fileSystem->ReadFile( "def/post_booth.def", NULL ) <= 0 ||
								  fileSystem->ReadFile( "def/base_security.def", NULL ) <= 0 ||
								  fileSystem->ReadFile( "models/jk2/base_security_officer.md5mesh", NULL ) <= 0 ) ) {
					common->Warning(
						"jkxQ3Convert: Post tower reinforcement 137 needs the E-11 officer and supply key bundle" );
					return false;
				}
				const char *stem  = officer ? "post_tower_wave_officer" : "post_tower_wave_trooper";
				bool	   &bound = officer ? towerOfficerBound : towerTrooperBound;
				idStr::snPrintf( runner.sourceScript, sizeof( runner.sourceScript ), "scripts/kejim_post/%s.ibi",
								 spawnScript );
				if ( !BindEncounterActorScript( assets, runner.sourceScript, stem, bound, bytes, translated, work,
												runners ) ) {
					return false;
				}
				idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s", stem );
				// The same retail officer archetype already drops the supply key in the booth encounter.
				idStr::Copynz( runner.actorSpawnDef, officer ? "post_booth_officer" : "stormtrooper",
							   sizeof( runner.actorSpawnDef ) );
				if ( !officer ) {
					idStr::Copynz( runner.actorNavParameter, "st_patrol12", sizeof( runner.actorNavParameter ) );
					idStr::Copynz( runner.actorSecondNavParameter, secondGoal,
								   sizeof( runner.actorSecondNavParameter ) );
					runner.numericParmCount	 = 3;
					runner.numericParms[ 2 ] = waitMilliseconds;
				}
				runner.actorSpawnCombat = true;
				runners.entries.Append( runner );
				continue;
			}
			if ( upperGuard ) {
				if ( !haveGuardAssets ) {
					common->Warning( "jkxQ3Convert: deferred Post upper guard %d (missing guard assets)", index );
					continue;
				}
				const int			  expectedFlags	   = index == 337 ? 256 : 0;
				const char			 *goal			   = index == 793 ? "investigate_upper1" : "investigate_upper";
				const int			  waitMilliseconds = index == 337 ? 1500 : ( index == 793 ? 750 : 0 );
				const entityString_t *spawn			   = entities.Find( index, "spawnscript" );
				const entityString_t *parm1			   = entities.Find( index, "parm1" );
				float				  wait			   = 0.0f;
				if ( flags != expectedFlags || runner.wait != 0 || runner.delay != 0 || count != 1 ||
					 callback[ 0 ] != '\0' || runner.scriptTargetName[ 0 ] != '\0' || guardTarget != NULL ||
					 entities.Entity( index )->pairCount != ( expectedFlags != 0 ? 7 : 6 ) || !hasRunnerOrigin ||
					 entities.Find( index, "angle" ) != NULL || entities.Find( index, "angles" ) != NULL ||
					 spawn == NULL || !entities.Equal( *spawn, "kejim_post/generic_go_silent_nearest" ) ||
					 parm1 == NULL || !entities.Equal( *parm1, goal ) ||
					 !entities.Scalar( index, "parm2", wait, found ) || !found || wait != float( waitMilliseconds ) ) {
					common->Warning( "jkxQ3Convert: cannot export Post upper guard %d (source contract)", index );
					return false;
				}
				const char *path = "scripts/kejim_post/generic_go_silent_nearest.ibi";
				if ( !BindEncounterActorScript( assets, path, "post_upper_guard", upperGuardBound, bytes, translated,
												work, runners ) ) {
					return false;
				}
				idStr::Copynz( runner.actorSpawnDef, "stormtrooper", sizeof( runner.actorSpawnDef ) );
				idStr::Copynz( runner.sourceScript, path, sizeof( runner.sourceScript ) );
				idStr::Copynz( runner.actorSpawnFunction, "icarus_post_upper_guard",
							   sizeof( runner.actorSpawnFunction ) );
				idStr::Copynz( runner.actorNavParameter, goal, sizeof( runner.actorNavParameter ) );
				runner.numericParmCount	 = 2;
				runner.numericParms[ 1 ] = waitMilliseconds;
				runner.excludedSkills	 = expectedFlags >> 8;
				runner.actorYaw			 = 0.0f;
				runner.actorSpawnCombat	 = true;
				runners.entries.Append( runner );
				continue;
			}
			if ( generatorGuard ) {
				const entityString_t *alias	   = entities.Find( index, "NPC_targetname" );
				const bool			  scripted = alias != NULL;
				// Raven's first NPC_Imperial flag selects the E-11 variant.
				constexpr int imperialBlaster = 1;
				if ( !haveGuardAssets || flags != ( imperial ? imperialBlaster : 0 ) || count != 1 ||
					 runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
					 runner.scriptTargetName[ 0 ] != '\0' || !hasRunnerOrigin ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) ||
					 ( imperial && ( !scripted || !entities.Equal( *alias, "gen_imp" ) ||
									 !MatchPostDeathDonorField( entities, index, "message", "goodie" ) ||
									 fileSystem->ReadFile( "def/post_booth.def", NULL ) <= 0 ) ) ||
					 ( scripted && !imperial && !entities.Equal( *alias, "gen1" ) &&
					   !entities.Equal( *alias, "gen2" ) ) ) {
					common->Warning( "jkxQ3Convert: deferred Post generator guard %d (source contract or assets)",
									 index );
					continue;
				}
				if ( scripted ) {
					const char *path = "scripts/kejim_post/anger_generator.ibi";
					const char *stem = "post_generator_anger";
					if ( !MatchPostDeathDonorField( entities, index, "angerscript", "kejim_post/anger_generator" ) ||
						 !MatchPostDeathDonorField( entities, index, "deathscript", "kejim_post/anger_generator" ) ||
						 !entities.CopyString( *alias, runner.scriptTargetName, sizeof( runner.scriptTargetName ) ) ||
						 !BindEncounterActorScript( assets, path, stem, generatorAngerBound, bytes, translated, work,
													runners ) ) {
						common->Warning( "jkxQ3Convert: cannot bind Post generator guard %d callbacks", index );
						return false;
					}
					idStr::snPrintf( runner.actorAngerFunction, sizeof( runner.actorAngerFunction ), "icarus_%s",
									 stem );
					idStr::Copynz( runner.actorDeathFunction, runner.actorAngerFunction,
								   sizeof( runner.actorDeathFunction ) );
				}
				idStr::Copynz( runner.actorSpawnDef, imperial ? "post_booth_officer" : "stormtrooper",
							   sizeof( runner.actorSpawnDef ) );
				runner.actorSpawnCombat = true;
				runner.actorSpawnRemovalAlias = scripted;
				runners.entries.Append( runner );
				continue;
			}
			if ( warehouseGuard ) {
				const entityString_t *anger	   = entities.Find( index, "angerscript" );
				const bool			  scripted = index != 325;
				if ( !haveGuardAssets || flags != 0 || runner.wait != 0 || runner.delay != 0 || count != 1 ||
					 callback[ 0 ] != '\0' || entities.Find( index, "origin" ) == NULL ||
					 entities.Entity( index )->pairCount != 5 ||
					 ( scripted ? anger == NULL || !entities.Equal( *anger, "kejim_post/run_anger_warehouse" )
								: anger != NULL ) ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ) {
					common->Warning( "jkxQ3Convert: deferred Post warehouse guard %d (source contract or assets)",
									 index );
					continue;
				}
				if ( scripted ) {
					if ( !BindEncounterActorScript( assets, "scripts/kejim_post/run_anger_warehouse.ibi",
													"post_warehouse_anger", warehouseAngerBound, bytes, translated,
													work, runners ) ) {
						return false;
					}
					idStr::Copynz( runner.actorAngerFunction, "icarus_post_warehouse_anger",
								   sizeof( runner.actorAngerFunction ) );
				}
				idStr::Copynz( runner.actorSpawnDef, "stormtrooper", sizeof( runner.actorSpawnDef ) );
				runner.actorSpawnCombat = true;
				runners.entries.Append( runner );
				continue;
			}
			if ( fieldRunner || turretRunner || catwalkGuard ) {
				int				  spawnIndex = index == 218 ? 0 : 1;
				int				  useIndex	 = turretRunner ? 3 : 2;
				const char		 *spawnPath	 = spawnIndex == 0 ? "kejim_base/stand_shoot" : "common/standnoshoot";
				const char		 *usePath	 = turretRunner ? "kejim_base/nav_turret_death" : "common/runnoshoot_guard";
				const char		 *goal		 = index == 218 ? "nav_cells2" : "nav_cells1";
				const char		 *alias		 = index == 218 ? "ffield_runner1" : "ffield_runner2";
				if ( turretRunner ) {
					goal  = index == 1012 ? "nav_turret_death1" : "nav_turret_death2";
					alias = index == 1012 ? "deadman1" : "deadman2";
				}
				if ( catwalkGuard ) {
					const bool crouched = index == 1010;
					spawnIndex			= crouched ? 4 : standNoFleeScript;
					useIndex			= attackKyleScript;
					spawnPath			= crouched ? "common/crouchshoot" : "common/standshootnoflee";
					usePath				= "common/madatkyle";
					goal				= "";
					alias				= crouched ? "catwalk_killa1" : "catwalk_killa2";
				}
				const entityString_t *pain			= entities.Find( index, "painscript" );
				const entityString_t *authoredSpawn = entities.Find( index, "spawnscript" );
				const entityString_t *authoredGoal	= entities.Find( index, "parm1" );
				if ( !haveGuardAssets || flags != 0 || runner.wait != 0 || runner.delay != 0 || count != 1 ||
					 entities.Entity( index )->pairCount != ( catwalkGuard ? 7 : ( turretRunner ? 9 : 8 ) ) ||
					 authoredSpawn == NULL || !entities.Equal( *authoredSpawn, spawnPath ) ||
					 ( catwalkGuard ? authoredGoal != NULL
									: authoredGoal == NULL || !entities.Equal( *authoredGoal, goal ) ) ||
					 strcmp( callback, usePath ) != 0 ||
					 ( turretRunner && ( pain == NULL || !entities.Equal( *pain, usePath ) ) ) ||
					 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
								  sizeof( runner.scriptTargetName ) ) ||
					 strcmp( runner.scriptTargetName, alias ) != 0 ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ) {
					common->Warning(
						"jkxQ3Convert: cannot export Base scripted encounter guard %d (source contract or assets)",
						index );
					return false;
				}
				if ( !BindEncounterActorScript(
						 assets, encounterActorPaths[ spawnIndex ], encounterActorStems[ spawnIndex ],
						 encounterActorScriptsBound[ spawnIndex ], bytes, translated, work, runners ) ||
					 !BindEncounterActorScript( assets, encounterActorPaths[ useIndex ],
												encounterActorStems[ useIndex ], encounterActorScriptsBound[ useIndex ],
												bytes, translated, work, runners ) ) {
					return false;
				}
				idStr::Copynz( runner.actorSpawnDef, "stormtrooper", sizeof( runner.actorSpawnDef ) );
				idStr::snPrintf( runner.sourceScript, sizeof( runner.sourceScript ), "scripts/%s.ibi", spawnPath );
				idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s",
								 encounterActorStems[ spawnIndex ] );
				idStr::snPrintf( runner.actorUseFunction, sizeof( runner.actorUseFunction ), "icarus_%s",
								 encounterActorStems[ useIndex ] );
				runner.actorUseOnPain = turretRunner;
				idStr::Copynz( runner.actorNavParameter, goal, sizeof( runner.actorNavParameter ) );
				runner.actorSpawnCombat = true;
				runners.entries.Append( runner );
				if ( turretRunner ) {
					++turretRunnerCount;
				} else if ( catwalkGuard ) {
					++coolantGuardCount;
				} else {
					++fieldRunnerCount;
				}
				continue;
			}
			if ( elevatorGuard ) {
				const int			  expectedFlags = index == 1037 ? 768 : 0;
				const entityString_t *sourceSpawn	= entities.Find( index, "spawnscript" );
				if ( !haveGuardAssets || flags != expectedFlags || count != 1 || runner.wait != 0 ||
					 runner.delay != 0 || callback[ 0 ] != '\0' || entities.Find( index, "origin" ) == NULL ||
					 entities.Entity( index )->pairCount != ( expectedFlags != 0 ? 6 : 5 ) || sourceSpawn == NULL ||
					 !entities.Equal( *sourceSpawn, "common/standshootnoflee" ) ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ) {
					common->Warning( "jkxQ3Convert: cannot export Base elevator guard %d (source contract or assets)",
									 index );
					return false;
				}
				const char *spawnPath = encounterActorPaths[ standNoFleeScript ];
				const char *spawnStem = encounterActorStems[ standNoFleeScript ];
				if ( !BindEncounterActorScript( assets, spawnPath, spawnStem,
												encounterActorScriptsBound[ standNoFleeScript ], bytes, translated,
												work, runners ) ) {
					return false;
				}
				idStr::Copynz( runner.actorSpawnDef, "stormtrooper", sizeof( runner.actorSpawnDef ) );
				idStr::Copynz( runner.sourceScript, spawnPath, sizeof( runner.sourceScript ) );
				idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s",
								 spawnStem );
				runner.actorSpawnCombat = true;
				runner.excludedSkills	= expectedFlags >> 8;
				runners.entries.Append( runner );
				++elevatorGuardCount;
				continue;
			}
			if ( cutterGuard ) {
				const int			  sourceFlags = index == 197 || index == 1052 ? 768 : ( index == 1047 ? 256 : 0 );
				const entityString_t *spawn		  = entities.Find( index, "spawnscript" );
				if ( !haveGuardAssets || ( index != 197 && ( index < 1047 || index > 1052 ) ) || flags != sourceFlags ||
					 count != 1 || runner.wait != 0 || runner.delay != 0 ||
					 entities.Entity( index )->pairCount != ( sourceFlags == 0 ? 4 : 5 ) || spawn == NULL ||
					 !entities.Equal( *spawn, "common/madatkyle" ) || entities.Find( index, "origin" ) == NULL ) {
					common->Warning( "jkxQ3Convert: cannot export Base cutter guard %d", index );
					return false;
				}
				if ( !BindEncounterActorScript(
						 assets, encounterActorPaths[ attackKyleScript ], encounterActorStems[ attackKyleScript ],
						 encounterActorScriptsBound[ attackKyleScript ], bytes, translated, work, runners ) ) {
					return false;
				}
				idStr::Copynz( runner.actorSpawnDef, "stormtrooper", sizeof( runner.actorSpawnDef ) );
				idStr::Copynz( runner.sourceScript, encounterActorPaths[ attackKyleScript ],
							   sizeof( runner.sourceScript ) );
				idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s",
								 encounterActorStems[ attackKyleScript ] );
				runner.actorSpawnCombat = true;
				runner.excludedSkills	= sourceFlags >> 8;
				runners.entries.Append( runner );
				++cutterGuardCount;
				continue;
			}
			if ( crystalGuard || podGuard || coolantGuard ) {
				// Raven reserves bits 8 through 10 for the three difficulty exclusions.
				const int difficultyShift = 8;
				const int difficultyMask  = 7 << difficultyShift;
				const int sourceFlags	  = static_cast<int>( flags );
				if ( !haveGuardAssets || ( sourceFlags & ~difficultyMask ) != 0 ||
					 ( podOfficer && fileSystem->ReadFile( "def/base_security.def", NULL ) <= 0 ) ||
					 entities.Entity( index )->pairCount != ( entities.Find( index, "spawnflags" ) != NULL ? 5 : 4 ) ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ) {
					common->Warning(
						"jkxQ3Convert: cannot export Base encounter guard %d (missing assets or unsupported fields)",
						index );
					return false;
				}
				idStr::Copynz( runner.actorSpawnDef, podOfficer ? "base_security_officer" : "stormtrooper",
							   sizeof( runner.actorSpawnDef ) );
				runner.actorSpawnCombat			= true;
				runner.excludedSkills			= sourceFlags >> difficultyShift;
				runners.entries.Append( runner );
				if ( podGuard ) {
					++podGuardCount;
				} else if ( coolantGuard ) {
					++coolantGuardCount;
				} else {
					++crystalGuardCount;
				}
				continue;
			}
			if ( labMiner ) {
				const char			 *spawnPath = index == 210 ? "kejim_base/ambush_crouch" : "kejim_base/ambush_stand";
				const entityString_t *authoredSpawn = entities.Find( index, "spawnscript" );
				if ( !haveGuardAssets || fileSystem->ReadFile( "def/base_lab_miners.def", NULL ) <= 0 ||
					 fileSystem->ReadFile( "models/jk2/base_miner_grip.md5anim", NULL ) <= 0 || flags != 32 ||
					 runner.delay != 0 || runner.wait != 0 || callback[ 0 ] != '\0' || authoredSpawn == NULL ||
					 !entities.Equal( *authoredSpawn, spawnPath ) || !hasRunnerOrigin ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ||
					 runner.actorYaw != ( index == 210 ? 360.0f : 45.0f ) ||
					 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
								  sizeof( runner.scriptTargetName ) ) ) {
					common->Warning(
						"jkxQ3Convert: cannot export Base lab miner %d (missing assets or unsupported fields)", index );
					return false;
				}
				runner.actorSpawnCombat = true;
				idStr::Copynz( runner.actorSpawnDef, "base_lab_miner", sizeof( runner.actorSpawnDef ) );
				idStr::snPrintf( runner.sourceScript, sizeof( runner.sourceScript ), "scripts/%s.ibi", spawnPath );
				runners.entries.Append( runner );
				continue;
			}
			if ( baseAmbushGuard ) {
				const char *spawnScript = baseAmbushCrouched ? "kejim_base/ambush_crouch2" : "kejim_base/ambush_stand";
				const entityString_t *authoredSpawn = entities.Find( index, "spawnscript" );
				float				  parm1			= 0.0f;
				if ( !haveGuardAssets || flags != 0 || runner.targetName[ 0 ] != '\0' ||
					 runner.scriptTargetName[ 0 ] != '\0' || callback[ 0 ] != '\0' || runner.wait != 0 ||
					 runner.delay != 0 || entities.Find( index, "origin" ) == NULL || authoredSpawn == NULL ||
					 !entities.Equal( *authoredSpawn, spawnScript ) ||
					 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
								  sizeof( runner.scriptTargetName ) ) ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) ||
					 !entities.Scalar( index, "parm1", parm1, found ) || ( found && parm1 != 7000.0f ) ||
					 ( baseAmbushCrouched &&
					   ( fileSystem->ReadFile( "models/jk2/stormtrooper_crouch_idle.md5anim", NULL ) <= 0 ||
						 fileSystem->ReadFile( "models/jk2/stormtrooper_crouch_walk.md5anim", NULL ) <= 0 ) ) ) {
					common->Warning(
						"jkxQ3Convert: deferred Base ambush guard %d (missing assets or unsupported fields)", index );
					continue;
				}
				runner.actorKind		  = MAP_ACTOR_BASE_AMBUSH_GUARD;
				runner.actorInitialCrouch = baseAmbushCrouched;
				runner.actorSpawnParm1	  = int( parm1 );
				idStr::snPrintf( runner.sourceScript, sizeof( runner.sourceScript ), "scripts/%s.ibi", spawnScript );
				runners.entries.Append( runner );
				++baseAmbushGuardCount;
				continue;
			}
			if ( postSquad ) {
				constexpr int difficultyMask = 256 | 512 | 1024;
				char		  spawnScript[ 128 ];
				if ( !haveGuardAssets || !hasRunnerOrigin || ( int( flags ) & ~difficultyMask ) != 0 || count != 1 ||
					 runner.delay != 0 || runner.wait != 0 || callback[ 0 ] != '\0' ||
					 entities.Find( index, "angerscript" ) != NULL || entities.Find( index, "deathscript" ) != NULL ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) ||
					 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
								  sizeof( runner.scriptTargetName ) ) ||
					 !RunnerText( entities, index, "spawnscript", spawnScript, sizeof( spawnScript ) ) ) {
					common->Warning( "jkxQ3Convert: unsupported Post humanoid %d for target %s", index,
									 runner.targetName );
					continue;
				}
				if ( spawnScript[ 0 ] != '\0' ) {
					int binding = 0;
					while ( binding < int( sizeof( postSquadScripts ) / sizeof( postSquadScripts[ 0 ] ) ) &&
							!MatchPostDeathDonorField( entities, index, "spawnscript",
													   postSquadScripts[ binding ].source, true ) ) {
						++binding;
					}
					if ( binding == int( sizeof( postSquadScripts ) / sizeof( postSquadScripts[ 0 ] ) ) ) {
						common->Warning( "jkxQ3Convert: unsupported Post squad script '%s' on entity %d for target %s",
										 spawnScript, index, runner.targetName );
						continue;
					}
					const postSquadScript_t &script = postSquadScripts[ binding ];
					idStr::snPrintf( runner.sourceScript, sizeof( runner.sourceScript ), "scripts/kejim_post/%s.ibi",
									 script.source );
					campaignSoundContext_t sounds = { assets, sceneStem, runners.sounds };
					if ( !BindEncounterActorScript( assets, runner.sourceScript, script.stem, postSquadBound[ binding ],
													bytes, translated, work, runners, &sounds ) ) {
						return false;
					}
					idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s",
									 script.stem );
					if ( script.navWait && ( !RunnerText( entities, index, "parm1", runner.actorNavParameter,
														  sizeof( runner.actorNavParameter ) ) ||
											 runner.actorNavParameter[ 0 ] == '\0' ) ) {
						return false;
					}
					if ( script.navWait || script.aim ) {
						const int slot = script.navWait ? 1 : 0;
						float	  value;
						if ( !entities.Scalar( index, script.navWait ? "parm2" : "parm1", value, found ) || !found ||
							 value < 0.0f || value > 600000.0f || value != float( int( value ) ) ) {
							return false;
						}
						runner.numericParmCount		= slot + 1;
						runner.numericParms[ slot ] = int( value );
					}
				}
				idStr::Copynz( runner.actorSpawnDef, imperial ? "default_imperial" : "stormtrooper",
							   sizeof( runner.actorSpawnDef ) );
				runner.actorSpawnCombat		  = true;
				runner.actorSpawnRemovalAlias = runner.scriptTargetName[ 0 ] != '\0';
				runner.excludedSkills		  = ( int( flags ) & difficultyMask ) >> 8;
				runners.entries.Append( runner );
				continue;
			}

			const entityString_t *angerScript = entities.Find( index, "angerscript" );
			const entityString_t *deathScript = entities.Find( index, "deathscript" );
			if ( !haveGuardAssets || flags != 0 || runner.targetName[ 0 ] != '\0' ||
				 runner.scriptTargetName[ 0 ] != '\0' || callback[ 0 ] != '\0' || runner.wait != 0 ||
				 runner.delay != 0 || entities.Find( index, "origin" ) == NULL ||
				 entities.Find( index, "spawnscript" ) != NULL || angerScript == NULL ||
				 !entities.Equal( *angerScript, "kejim_post/attack_kyle2" ) || deathScript == NULL ||
				 !entities.Equal( *deathScript, "kejim_post/attack_kyle2" ) ||
				 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
							  sizeof( runner.scriptTargetName ) ) ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) ) {
				common->Warning(
					"jkxQ3Convert: deferred shuttle guard %d (missing skeletal assets or unsupported fields)", index );
				continue;
			}
			runner.actorKind = MAP_ACTOR_STORMTROOPER;
			runners.entries.Append( runner );
			++shuttleGuardCount;
			continue;
		}
		if ( walkwayKyle ) {
			const char *alias = "ww_fake_kyle";
			const char *path  = "scripts/kejim_post/invincible.ibi";
			if ( flags != 96 || count != 1 || runner.delay != 0 || runner.wait != 0 || callback[ 0 ] != '\0' ||
				 runner.scriptTargetName[ 0 ] != '\0' || entities.Entity( index )->pairCount != 7 || !hasRunnerOrigin ||
				 !MatchPostDeathDonorField( entities, index, "spawnscript", "invincible", true ) ||
				 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
							  sizeof( runner.scriptTargetName ) ) ||
				 strcmp( runner.scriptTargetName, alias ) != 0 ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found || runner.actorYaw != 360 ) {
				common->Warning( "jkxQ3Convert: invalid Post walkway cinematic Kyle %d", index );
				return false;
			}
			if ( fileSystem->ReadFile( "def/cinematic2_actors.def", NULL ) <= 0 ||
				 fileSystem->ReadFile( "models/jk2/cinematic2_kyle.md5mesh", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred Post walkway Kyle (export jk2-cinematic2-actors first)" );
				continue;
			}
			assetReference_t	reference;
			icarusView_t		view;
			icarusInstruction_t instruction;
			icarusMember_t		field;
			icarusMember_t		value;
			icarusTranslation_t result = { };
			translated.Clear( false );
			if ( !assets.Find( path, reference ) || !assets.Read( reference, bytes, 128u ) ||
				 !view.Open( bytes.Ptr( ), bytes.Num( ) ) || view.Count( ) != 1 ||
				 !view.ReadInstruction( icarusView_t::FIRST_INSTRUCTION, instruction ) ||
				 instruction.opcode != ravenIcarus::ID_SET || instruction.flags != 0 || instruction.memberCount != 2 ||
				 !view.ReadMember( instruction, 0, field ) || field.Text( ) == NULL ||
				 strcmp( field.Text( ), "SET_INVINCIBLE" ) != 0 || !view.ReadMember( instruction, 1, value ) ||
				 value.Text( ) == NULL || strcmp( value.Text( ), "true" ) != 0 ||
				 !WriteIcarusScript( view, "post_walkway_fake_kyle", &translated, result ) ) {
				common->Warning( "jkxQ3Convert: invalid Post walkway Kyle callback '%s'", path );
				return false;
			}
			const uint64_t scriptWork = uint64_t( bytes.Num( ) ) * 3;
			const int	   length	  = translated.Length( );
			if ( scriptWork > work || length > RUNNER_SCRIPT_LIMIT - runners.script.Length( ) ||
				 runners.script.Write( translated.GetDataPtr( ), length ) != length ) {
				return false;
			}
			work -= scriptWork;
			idStr::Copynz( runner.sourceScript, path, sizeof( runner.sourceScript ) );
			idStr::Copynz( runner.actorSpawnDef, "cinematic2_kyle", sizeof( runner.actorSpawnDef ) );
			idStr::Copynz( runner.actorSpawnFunction, "icarus_post_walkway_fake_kyle",
						   sizeof( runner.actorSpawnFunction ) );
			runners.entries.Append( runner );
			++cinematicActorCount;
			continue;
		}
		if ( cinematic2Actor ) {
			const bool	kyleActor	  = index == 1283;
			const bool			  galakActor	= index == 1298;
			const char			 *alias		 = kyleActor	   ? "cinematic2_kyle"
											   : galakActor	   ? "cinematic_galak"
											   : index == 1347 ? "cinematic_officer1"
											   : index == 1291 ? "cinematic_officer2"
											   : index == 1296 ? "cinematic_officer3"
											   : index == 1683 ? "cinematic_officer4"
															   : "cinematic_officer5";
			const char			 *definition	= kyleActor	   ? "cinematic2_kyle"
												  : galakActor ? "cinematic2_galak"
															   : "cinematic2_imperial";
			const entityString_t *spawn		 = entities.Find( index, "spawnscript" );
			if ( flags != ( galakActor ? 224 : 96 ) || count != 1 || runner.delay != 0 || runner.wait != 0 ||
				 strcmp( runner.targetName, alias ) != 0 || callback[ 0 ] != '\0' ||
				 runner.scriptTargetName[ 0 ] != '\0' || entities.Find( index, "origin" ) == NULL ||
				 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
							  sizeof( runner.scriptTargetName ) ) ||
				 strcmp( runner.scriptTargetName, alias ) != 0 ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ||
				 ( kyleActor ? spawn == NULL || !entities.Equal( *spawn, "cinematics/cinematic2_start" )
							 : spawn != NULL ) ||
				 fileSystem->ReadFile( "def/cinematic2_actors.def", NULL ) <= 0 ||
				 fileSystem->ReadFile( va( "models/jk2/%s.md5mesh", definition ), NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred cinematic2 actor %d (%s): source contract or asset bundle",
								 index, alias );
				continue;
			}
			if ( kyleActor ) {
				idStr::Copynz( runner.sourceScript, "scripts/cinematics/cinematic2_start.ibi",
							   sizeof( runner.sourceScript ) );
				assetReference_t	reference;
				icarusView_t		view;
				icarusTranslation_t result = { };
				icarusInstruction_t instruction;
				icarusMember_t		target;
				translated.Clear( false );
				if ( !assets.Find( runner.sourceScript, reference ) || !assets.Read( reference, bytes, 1024 ) ||
					 !view.Open( bytes.Ptr( ), bytes.Num( ) ) || view.Count( ) != 1 ||
					 !view.ReadInstruction( icarusView_t::FIRST_INSTRUCTION, instruction ) ||
					 instruction.opcode != ravenIcarus::ID_USE || instruction.flags != 0 ||
					 instruction.memberCount != 1 || !view.ReadMember( instruction, 0, target ) ||
					 target.Text( ) == NULL || strcmp( target.Text( ), "cinematic2_script" ) != 0 ||
					 !WriteIcarusScript( view, "base_cinematic2_start", &translated, result ) ) {
					common->Warning( "jkxQ3Convert: deferred cinematic2 Kyle spawn callback" );
					continue;
				}
				const uint64_t scriptWork = uint64_t( bytes.Num( ) ) * 3;
				const int	   length	  = translated.Length( );
				if ( scriptWork > work || length > RUNNER_SCRIPT_LIMIT - runners.script.Length( ) ||
					 runners.script.Write( translated.GetDataPtr( ), length ) != length ) {
					return false;
				}
				work -= scriptWork;
			}
			const char *spawnDefinition = kyleActor && HaveCinematicHandProp( CINEMATIC_COMLINK_MODEL )
											  ? "cinematic2_kyle_with_props"
											  : definition;
			idStr::Copynz( runner.actorSpawnDef, spawnDefinition, sizeof( runner.actorSpawnDef ) );
			runners.entries.Append( runner );
			++cinematicActorCount;
			continue;
		}
		if ( index == 40 && strcmp( runner.targetName, "cinematic2_spawner" ) == 0 &&
			 strcmp( callback, "kejim_base/spawn_cin2_kyle" ) == 0 ) {
			bool hasOfficer6 = false;
			for ( int candidate = 0; candidate < entities.Count( ); ++candidate ) {
				const uint64_t searchWork = uint64_t( entities.Entity( candidate )->pairCount ) + 1;
				if ( searchWork > work ) {
					return false;
				}
				work -= searchWork;
				const entityString_t *target = entities.Find( candidate, "targetname" );
				if ( target != NULL && entities.Equal( *target, "cinematic_officer6" ) ) {
					hasOfficer6 = true;
					break;
				}
			}
			if ( !hasOfficer6 ) {
				common->Warning( "jkxQ3Convert: retail cinematic2 spawner calls absent target cinematic_officer6" );
			}
		}
		if ( cinematic3Actor ) {
			const bool	kyleActor	= index == 1472;
			const bool	janActor	= index == 1473;
			const char *alias =
				kyleActor ? "cinematic3_kyle" : ( janActor ? "cinematic3_jan" : "cinematic3_mon_mothma" );
			const int sourceFlags = 32 | 64 | 128; // CINEMATIC, NOTSOLID, STARTINSOLID.
			if ( flags != sourceFlags || count != 1 || runner.delay != 0 || runner.wait != 0 ||
				 runner.targetName[ 0 ] != '\0' || runner.scriptTargetName[ 0 ] != '\0' || callback[ 0 ] != '\0' ||
				 entities.Find( index, "origin" ) == NULL || entities.Find( index, "spawnscript" ) != NULL ||
				 entities.Find( index, "NPC_target" ) != NULL ||
				 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
							  sizeof( runner.scriptTargetName ) ) ||
				 strcmp( runner.scriptTargetName, alias ) != 0 ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found || !HaveCinematic3Actors( ) ) {
				common->Warning( "jkxQ3Convert: deferred cinematic3 actor %d (%s): source contract or asset bundle",
								 index, alias );
				continue;
			}
			runner.actorKind	  = kyleActor ? MAP_ACTOR_CINEMATIC3_KYLE
											  : ( janActor ? MAP_ACTOR_CINEMATIC3_JAN : MAP_ACTOR_CINEMATIC3_MOTHMA );
			runner.actorCinematic = true;
			runner.actorHandProps = !janActor && HaveCinematicHandProp( CINEMATIC_CRYSTAL_MODEL );
			runners.entries.Append( runner );
			++cinematicActorCount;
			continue;
		}
		if ( jan || cockpitKyle ) {
			const int  cinematic	= 32;
			const int  notSolid		= 64;
			const int  startInSolid = 128;
			const bool cockpitActor = cockpitJan || cockpitKyle;
			const bool validFlags =
				cockpitActor ? flags == cinematic + notSolid + startInSolid : ( flags == 0 || flags == cinematic );
			bool haveAssets = true;
			if ( cockpitActor ) {
				if ( !checkedCinematicActors ) {
					const char *const required[] = { "models/jk2/cinematic_jan.md5mesh",
													 "models/jk2/cinematic_kyle.md5mesh", "def/cinematic_actors.def" };
					haveCinematicActors			 = true;
					for ( int i = 0; i < int( sizeof( required ) / sizeof( required[ 0 ] ) ); ++i ) {
						haveCinematicActors &= fileSystem->ReadFile( required[ i ], NULL ) > 0;
					}
					checkedCinematicActors = true;
				}
				haveAssets = haveCinematicActors;
			} else {
				const char *const required[] = { "models/jk2/jan.md5mesh", "models/jk2/jan_idle.md5anim",
												 "models/jk2/jan_walk.md5anim", "models/jk2/jan_run.md5anim" };
				for ( int i = 0; i < int( sizeof( required ) / sizeof( required[ 0 ] ) ); ++i ) {
					haveAssets &= fileSystem->ReadFile( required[ i ], NULL ) > 0;
				}
			}
			if ( !haveAssets || !validFlags || runner.targetName[ 0 ] != '\0' || callback[ 0 ] != '\0' ||
				 runner.delay != 0 ||
				 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
							  sizeof( runner.scriptTargetName ) ) ||
				 runner.scriptTargetName[ 0 ] == '\0' ||
				 !RunnerText( entities, index, "NPC_target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) ) {
				common->Warning(
					"jkxQ3Convert: deferred %s entity %d (missing skeletal assets or unsupported spawn fields)",
					cockpitActor ? "cockpit actor" : "Jan", index );
				continue;
			}
			runner.actorCinematic = cockpitActor || flags == cinematic;
			if ( cockpitActor ) {
				runner.actorKind = cockpitJan ? MAP_ACTOR_CINEMATIC_JAN : MAP_ACTOR_CINEMATIC_KYLE;
				++cinematicActorCount;
			} else {
				const bool crouchReady =
					fileSystem->ReadFile( "def/jan_crouch.def", NULL ) > 0 &&
					fileSystem->ReadFile( "models/jk2/jan_crouch_idle.md5anim", NULL ) > 0 &&
					fileSystem->ReadFile( "models/jk2/jan_crouch_walk.md5anim", NULL ) > 0 &&
					fileSystem->ReadFile( "models/jk2/jan_crouch_walk_backwards.md5anim", NULL ) > 0;
				const bool liftReady = crouchReady && fileSystem->ReadFile( "def/jan_lift.def", NULL ) > 0 &&
									   fileSystem->ReadFile( "models/jk2/jan_both_headnod.md5anim", NULL ) > 0;
				runner.actorKind = crouchReady ? MAP_ACTOR_JAN_CROUCH_READY : MAP_ACTOR_JAN;
				if ( liftReady ) {
					runner.actorKind =
						fileSystem->ReadFile( "def/jan_armed.def", NULL ) > 0 &&
								fileSystem->ReadFile( "def/shuttle_guards.def", NULL ) > 0 &&
								fileSystem->ReadFile( "models/jk2/stormtrooper_ranged_attack.md5anim", NULL ) > 0
							? MAP_ACTOR_JAN_ARMED_READY
							: MAP_ACTOR_JAN_LIFT_READY;
				}
				runner.actorJanBoothReady = runner.actorKind == MAP_ACTOR_JAN_ARMED_READY &&
											idStr::Icmp( runner.scriptTargetName, "jan" ) == 0 && HaveJanBoothClips( );
				++janCount;
			}
			runners.entries.Append( runner );
			continue;
		}
		if ( cinematicAudio != NULL ) {
			const entityString_t *sample = entities.Find( index, cinematicAudio->sourceKey );
			const int			  expectedFields =
				4 + int( !cinematicAudio->music && entities.Find( index, "spawnflags" ) != NULL );
			if ( entities.Entity( index )->pairCount != expectedFields || flags != cinematicAudio->flags ||
				 !hasRunnerOrigin || sample == NULL || !entities.Equal( *sample, cinematicAudio->sourceValue ) ) {
				common->Warning( "jkxQ3Convert: deferred Kejim audio '%s' (unsupported source fields)",
								 cinematicAudio->alias );
				++deferred;
				continue;
			}
			campaignSoundContext_t soundContext = { assets, sceneStem, runners.sounds };
			const bool				globalOneShot = !cinematicAudio->music && cinematicAudio->flags == 4;
			const icarusSoundMode_t mode		  = globalOneShot ? ICARUS_SOUND_GLOBAL : ICARUS_SOUND_DEFAULT;
			if ( !CollectCampaignAudio( soundContext, cinematicAudio->sample, mode, cinematicAudio->music,
										runner.cockpitSound ) ) {
				common->Warning( "jkxQ3Convert: deferred Kejim audio '%s' (missing '%s' or sound budget exhausted)",
								 cinematicAudio->alias, cinematicAudio->sample );
				++deferred;
				continue;
			}
			const bool startsLooping  = cinematicAudio->flags == 1;
			// Raven flags 1 and 2 control looping. Flag 8 only selects the emitter.
			runner.sourceOneShotSpeaker = !cinematicAudio->music && ( cinematicAudio->flags & 3 ) == 0;
			runner.sourceSpeakerGlobal	= globalOneShot;
			runner.cinematicAudio		= !startsLooping && !runner.sourceOneShotSpeaker;
			runner.cinematicMusic	  = cinematicAudio->music;
			runner.stageLoopSpeaker	  = startsLooping || cinematicAudio->flags == 2;
			runner.speakerOnActivator = ( cinematicAudio->flags & 8 ) != 0;
			runners.entries.Append( runner );
			++cinematicAudioCount;
			if ( index == 1 ) {
				common->Printf( "jkxQ3Convert: cinematic2 restart_music02 restores the Kejim Base explore loop\n" );
			}
			continue;
		}
		if ( cockpitSpeaker ) {
			const int	loopOn	  = 1;
			const int	broadcast = 4;
			const bool	first	  = entities.Equal( *pointName, "cin1_sound1" );
			const char *expectedSound =
				first ? "sound/ambience/cockpit_screen1_lp.wav" : "sound/ambience/cockpit_screen2_lp.wav";
			const entityString_t *sample	  = entities.Find( index, "noise" );
			const entityString_t *spawnScript = entities.Find( index, "spawnscript" );
			if ( flags != loopOn + broadcast || runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
				 runner.scriptTargetName[ 0 ] != '\0' || entities.Find( index, "origin" ) == NULL ||
				 entities.Find( index, "target" ) != NULL || entities.Find( index, "soundSet" ) != NULL ||
				 entities.Find( index, "random" ) != NULL || sample == NULL ||
				 !entities.Equal( *sample, expectedSound ) ||
				 ( spawnScript != NULL &&
				   ( !first || !entities.Equal( *spawnScript, "cinematics/cinematic1_sounds" ) ) ) ) {
				common->Warning( "jkxQ3Convert: deferred cockpit speaker %d (unsupported source fields)", index );
				continue;
			}
			campaignSoundContext_t soundContext = { assets, sceneStem, runners.sounds };
			if ( !CollectCampaignSound( expectedSound, 0, ICARUS_SOUND_DEFAULT, runner.cockpitSound, &soundContext ) ) {
				common->Warning( "jkxQ3Convert: deferred cockpit speaker %d (missing '%s' or sound budget exhausted)",
								 index, expectedSound );
				continue;
			}
			if ( spawnScript != NULL ) {
				common->Warning( "jkxQ3Convert: cockpit speaker %d loop exported; randomized spawn callback deferred",
								 index );
			}
			runners.entries.Append( runner );
			++cockpitSpeakerCount;
			continue;
		}
		if ( lookPoint ) {
			if ( flags != 0 || runner.delay != 0 || runner.wait != 0 || callback[ 0 ] != '\0' ||
				 runner.scriptTargetName[ 0 ] != '\0' || entities.Find( index, "origin" ) == NULL ||
				 entities.Find( index, "target" ) != NULL || entities.Find( index, "model" ) != NULL ) {
				common->Warning( "jkxQ3Convert: deferred cinematic look point %d (unsupported source fields)", index );
				continue;
			}
			runner.lookPoint = true;
			runners.entries.Append( runner );
			continue;
		}
		if ( radarDish ) {
			const entityString_t *model	 = entities.Find( index, "model" );
			const char			 *native = "models/jk2/post_radar_dish.lwo";
			if ( model == NULL || !entities.Equal( *model, "models/map_objects/kejim/dish.md3" ) || !hasRunnerOrigin ||
				 fileSystem->ReadFile( native, NULL ) <= 0 ||
				 !entities.Vector( index, "mins", runner.scriptedModelBounds[ 0 ], found ) || !found ||
				 !entities.Vector( index, "maxs", runner.scriptedModelBounds[ 1 ], found ) || !found ) {
				common->Warning( "jkxQ3Convert: missing Kejim radar dish model or authored bounds" );
				return false;
			}
			runner.scriptedMover = true;
			runner.visualMover	 = true;
			idStr::Copynz( runner.scriptedModel, native, sizeof( runner.scriptedModel ) );
			runners.entries.Append( runner );
			continue;
		}
		if ( index == 1714 && crystalMover ) {
			const entityString_t *model		  = entities.Find( index, "model" );
			const entityString_t *angle		  = entities.Find( index, "angle" );
			const char			 *nativeModel = "models/jk2/base_desk_crystal.lwo";
			if ( model == NULL || !entities.Equal( *model, "models/map_objects/cinematics/crystal3.md3" ) ||
				 angle == NULL || !entities.Equal( *angle, "225" ) || !hasRunnerOrigin || flags != 0 ||
				 entities.Entity( index )->pairCount != 8 ||
				 strcmp( runner.scriptTargetName, "cin3_deskcrystal" ) != 0 ||
				 strcmp( runner.targetName, "cin3_deskcrystal" ) != 0 ||
				 fileSystem->ReadFile( nativeModel, NULL ) <= 0 ||
				 !entities.Vector( index, "mins", runner.scriptedModelBounds[ 0 ], found ) || !found ||
				 !entities.Vector( index, "maxs", runner.scriptedModelBounds[ 1 ], found ) || !found ) {
				common->Warning(
					"jkxQ3Convert: deferred cinematic desk crystal %d (missing asset or unexpected fields)", index );
				continue;
			}
			runner.scriptedMover	   = true;
			runner.cinematicCrystal	   = true;
			runner.cinematicCrystalYaw = 225.0f;
			idStr::Copynz( runner.scriptedModel, nativeModel, sizeof( runner.scriptedModel ) );
			runners.entries.Append( runner );
			continue;
		}
		if ( crystalCutter ) {
			const int			  useModel		 = 32;
			const int			  useNotBreak	 = 64;
			const entityString_t *model			 = entities.Find( index, "model" );
			const char			 *baseModel		 = "models/jk2/base_cutter_machine.lwo";
			const char			 *alternateModel = "models/jk2/base_cutter_machine_used.lwo";
			if ( entities.Entity( index )->pairCount != 7 || flags != ( useModel | useNotBreak ) || model == NULL ||
				 !entities.Equal( *model, "models/map_objects/kejim/cutter.md3" ) || !hasRunnerOrigin ||
				 fileSystem->ReadFile( baseModel, NULL ) <= 0 || fileSystem->ReadFile( alternateModel, NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred Base crystal cutter %d (unsupported fields or missing assets)",
								 index );
				continue;
			}
			idStr::Copynz( runner.scriptedModel, baseModel, sizeof( runner.scriptedModel ) );
			idStr::Copynz( runner.alternateModel, alternateModel, sizeof( runner.alternateModel ) );
			runners.entries.Append( runner );
			++usableCount;
			continue;
		}
		if ( index == 1713 && classname != NULL && entities.Equal( *classname, "misc_model_breakable" ) &&
			 idStr::Icmp( runner.scriptTargetName, "cinematic3_crystal" ) == 0 ) {
			const entityString_t *model		  = entities.Find( index, "model" );
			const entityString_t *angle		  = entities.Find( index, "angle" );
			const char			 *nativeModel = "models/jk2/base_cinematic_crystal.lwo";
			if ( model == NULL || !entities.Equal( *model, "models/map_objects/cinematics/crystal2.md3" ) ||
				 angle == NULL || !entities.Equal( *angle, "170" ) || !hasRunnerOrigin || flags != 0 ||
				 entities.Entity( index )->pairCount != 7 || fileSystem->ReadFile( nativeModel, NULL ) <= 0 ||
				 !entities.Vector( index, "mins", runner.scriptedModelBounds[ 0 ], found ) || !found ||
				 !entities.Vector( index, "maxs", runner.scriptedModelBounds[ 1 ], found ) || !found ) {
				common->Warning( "jkxQ3Convert: deferred cinematic crystal %d (missing asset or unexpected fields)",
								 index );
				continue;
			}
			const char *const	 paths[]	   = { "scripts/roff/cinematic3_crystal_rotate.rof",
												   "scripts/roff/cinematic3_crystal_lower.rof" };
			const int			 frameCounts[] = { 60, 40 };
			campaignRunContext_t context	   = { assets, work };
			for ( int clipIndex = 0; clipIndex < 2; ++clipIndex ) {
				roffClip_t clip;
				if ( !LoadCampaignIcarusRun( paths[ clipIndex ], bytes, 20 + ROFF_FRAME_LIMIT * 32, &context ) ||
					 !ReadRoffClip( bytes.Ptr( ), bytes.Num( ), clip ) || clip.frameCount != frameCounts[ clipIndex ] ||
					 clip.milliseconds != 50 ) {
					common->Warning( "jkxQ3Convert: deferred cinematic crystal ROFF '%s'", paths[ clipIndex ] );
					break;
				}
				runner.scriptedRoffs.Append( clip );
			}
			if ( runner.scriptedRoffs.Num( ) != 2 ) {
				continue;
			}
			runner.scriptedMover	   = true;
			runner.cinematicCrystal	   = true;
			runner.cinematicCrystalYaw = 170.0f;
			idStr::Copynz( runner.scriptedModel, nativeModel, sizeof( runner.scriptedModel ) );
			runners.entries.Append( runner );
			continue;
		}
		if ( crystalPod ) {
			const entityString_t *model		  = entities.Find( index, "model" );
			const entityString_t *minimum	  = entities.Find( index, "mins" );
			const entityString_t *maximum	  = entities.Find( index, "maxs" );
			const char			 *nativeModel = "models/jk2/base_cutter_crystal.lwo";
			float				  speed		  = 0.0f;
			float				  health	  = 0.0f;
			float				  splash	  = 0.0f;
			float				  radius	  = 0.0f;
			float				  material	  = 0.0f;
			if ( model == NULL || !entities.Equal( *model, "models/map_objects/kejim/inc_mod.md3" ) ||
				 entities.Find( index, "origin" ) == NULL || minimum == NULL ||
				 !entities.Equal( *minimum, "-12 -13 1" ) || maximum == NULL ||
				 !entities.Equal( *maximum, "12 12 258" ) || flags != 73 || runner.delay != 0 || runner.wait != 0 ||
				 callback[ 0 ] != '\0' || runner.targetName[ 0 ] != '\0' || entities.Find( index, "target" ) != NULL ||
				 entities.Find( index, "angle" ) != NULL || entities.Find( index, "angles" ) != NULL ||
				 !entities.Vector( index, "mins", runner.scriptedModelBounds[ 0 ], found ) || !found ||
				 !entities.Vector( index, "maxs", runner.scriptedModelBounds[ 1 ], found ) || !found ||
				 !entities.Scalar( index, "speed", speed, found ) || !found || speed != 15.0f ||
				 !entities.Scalar( index, "health", health, found ) || !found || health != 20.0f ||
				 !entities.Scalar( index, "splashDamage", splash, found ) || !found || splash != 50.0f ||
				 !entities.Scalar( index, "splashRadius", radius, found ) || !found || radius != 75.0f ||
				 !entities.Scalar( index, "material", material, found ) || !found || material != 6.0f ||
				 fileSystem->ReadFile( nativeModel, NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred Base crystal pod %d (source fields or crystal model)", index );
				continue;
			}
			runner.scriptedMover = true;
			runner.crystalPod	 = true;
			idStr::Copynz( runner.scriptedModel, nativeModel, sizeof( runner.scriptedModel ) );
			runners.entries.Append( runner );
			++usableCount;
			continue;
		}
		if ( crystalMover && index == 149 ) {
			const entityString_t *model		  = entities.Find( index, "model" );
			const entityString_t *minimum	  = entities.Find( index, "mins" );
			const entityString_t *maximum	  = entities.Find( index, "maxs" );
			const entityString_t *inTag		  = entities.Find( 151, "targetname" );
			const entityString_t *outTag	  = entities.Find( 150, "targetname" );
			const entityString_t *inClass	  = entities.Find( 151, "classname" );
			const entityString_t *outClass	  = entities.Find( 150, "classname" );
			const char			 *nativeModel = "models/jk2/base_cutter_crystal.lwo";
			if ( model == NULL || !entities.Equal( *model, "models/map_objects/kejim/inc_mod.md3" ) ||
				 !hasRunnerOrigin || minimum == NULL || !entities.Equal( *minimum, "-12 -13 1" ) || maximum == NULL ||
				 !entities.Equal( *maximum, "12 12 258" ) || inTag == NULL || !entities.Equal( *inTag, "crystal_in" ) ||
				 outTag == NULL || !entities.Equal( *outTag, "crystal_out" ) || inClass == NULL ||
				 !entities.Equal( *inClass, "ref_tag" ) || outClass == NULL ||
				 !entities.Equal( *outClass, "ref_tag" ) ||
				 idStr::Icmp( runner.scriptTargetName, "cutter_crystal" ) != 0 || runner.targetName[ 0 ] != '\0' ||
				 flags != 1 || runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
				 entities.Find( index, "target" ) != NULL || entities.Find( index, "health" ) != NULL ||
				 entities.Find( index, "angle" ) != NULL || entities.Find( index, "angles" ) != NULL ||
				 !RunnerText( entities, index, "parm1", runner.scriptedModelParms[ 0 ],
							  sizeof( runner.scriptedModelParms[ 0 ] ) ) ||
				 !RunnerText( entities, index, "parm2", runner.scriptedModelParms[ 1 ],
							  sizeof( runner.scriptedModelParms[ 1 ] ) ) ||
				 idStr::Icmp( runner.scriptedModelParms[ 0 ], "crystal_in" ) != 0 ||
				 idStr::Icmp( runner.scriptedModelParms[ 1 ], "crystal_out" ) != 0 ||
				 !entities.Vector( index, "mins", runner.scriptedModelBounds[ 0 ], found ) || !found ||
				 !entities.Vector( index, "maxs", runner.scriptedModelBounds[ 1 ], found ) || !found ||
				 fileSystem->ReadFile( nativeModel, NULL ) <= 0 ) {
				common->Warning(
					"jkxQ3Convert: deferred Base cutter crystal %d (missing asset or unverified authored fields)",
					index );
				continue;
			}
			runner.scriptedMover = true;
			idStr::Copynz( runner.scriptedModel, nativeModel, sizeof( runner.scriptedModel ) );
			runners.entries.Append( runner );
			++usableCount;
			continue;
		}
		if ( beamTrain != NULL ) {
			if ( callback[ 0 ] != '\0' || runner.delay != 0 || runner.wait != 0 ||
				 runner.scriptTargetName[ 0 ] != '\0' ||
				 !ReadKejimBeamTrain( bsp, entities, *beamTrain, flags, runner, work ) ) {
				common->Warning( "jkxQ3Convert: unsupported Kejim moving beam train %d", index );
				return false;
			}
			runners.entries.Append( runner );
			++beamTrainCount;
			continue;
		}
		if ( tubeStage != 0 ) {
			const entityString_t *effect = entities.Find( index, "fxFile" );
			if ( effect == NULL || !entities.Equal( *effect, va( "kejim/tube%d", tubeStage ) ) || flags != 1 ||
				 entities.Entity( index )->pairCount != 5 || entities.Find( index, "origin" ) == NULL ||
				 fileSystem->ReadFile( va( "effects/jk2/base_tube%d.fx", tubeStage ), NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred tube effect %d (unsupported settings or missing tube bundle)",
								 index );
				continue;
			}
			runner.tubeEffectStage = tubeStage;
			runners.entries.Append( runner );
			++tubeEffectCount;
			continue;
		}
		if ( fuelSmoke != NULL ) {
			const postFuelSmoke_t &source = *fuelSmoke;
			float				   aim[ 3 ];
			if ( flags != 1 || entities.Entity( index )->pairCount != 6 ||
				 !MatchPostDeathDonorField( entities, index, "classname", "fx_runner" ) ||
				 !MatchPostDeathDonorField( entities, index, "targetname", "fuel_smoke" ) ||
				 !MatchPostDeathDonorField( entities, index, "fxFile", "black_smoke2" ) || !hasRunnerOrigin ||
				 !MatchPostDeathDonorField( entities, index, "target", source.aimAlias ) ||
				 !MatchPostDeathDonorField( entities, source.aimEntity, "targetname", source.aimAlias ) ||
				 !MatchPostDeathDonorField( entities, source.aimEntity, "classname", "target_position" ) ||
				 !entities.Vector( source.aimEntity, "origin", aim, found ) || !found ) {
				common->Warning( "jkxQ3Convert: invalid Post fuel smoke %d", index );
				return false;
			}
			const char *effect = "effects/jk2/post_fuel_smoke";
			if ( fileSystem->ReadFile( va( "%s.fx", effect ), NULL ) <= 0 ||
				 declManager->FindType( DECL_EFFECT, effect, false ) == NULL ) {
				common->Warning( "jkxQ3Convert: deferred Post fuel smoke %d (run jk2-post-fuel-smoke)", index );
				if ( baseExitStem != NULL ) {
					return false;
				}
				continue;
			}
			const idVec3 direction( aim[ 0 ] - runner.origin[ 0 ], aim[ 1 ] - runner.origin[ 1 ],
									aim[ 2 ] - runner.origin[ 2 ] );
			const idMat3 axis = direction.ToAngles( ).ToMat3( );
			memcpy( runner.aimedEffectAxis, axis.ToFloatPtr( ), sizeof( runner.aimedEffectAxis ) );
			runner.fuelPulseDelay = 200;
			runner.fuelSmoke	  = true;
			runners.entries.Append( runner );
			++tubeEffectCount;
			continue;
		}
		if ( fuelPulse != NULL ) {
			const postFuelPulse_t &source	   = *fuelPulse;
			const bool			   hasSoundSet = source.jitter == 0;
			float				   aim[ 3 ];
			if ( flags != 5 || entities.Entity( index )->pairCount != ( hasSoundSet ? 7 : 8 ) || !hasRunnerOrigin ||
				 !MatchPostDeathDonorField( entities, index, "fxFile",
											source.large ? "env/mini_flamejet" : "env/mini_flamejet2" ) ||
				 !MatchPostDeathDonorField( entities, index, "delay", hasSoundSet ? "" : va( "%d", source.delay ) ) ||
				 !MatchPostDeathDonorField( entities, index, "random", hasSoundSet ? "" : va( "%d", source.jitter ) ) ||
				 !MatchPostDeathDonorField( entities, index, "soundSet", hasSoundSet ? "flamejet_lp" : "" ) ||
				 !MatchPostDeathDonorField( entities, index, "target", source.aimAlias ) ||
				 !MatchPostDeathDonorField( entities, source.aimEntity, "targetname", source.aimAlias ) ||
				 !MatchPostDeathDonorField( entities, source.aimEntity, "classname", "target_position" ) ||
				 !entities.Vector( source.aimEntity, "origin", aim, found ) || !found ) {
				common->Warning( "jkxQ3Convert: invalid Post walkway fuel jet %d", index );
				return false;
			}
			const char *effect = source.large ? "effects/jk2/post_fuel_jet_large" : "effects/jk2/post_fuel_jet";
			if ( fileSystem->ReadFile( va( "%s.fx", effect ), NULL ) <= 0 ||
				 declManager->FindType( DECL_EFFECT, effect, false ) == NULL ) {
				common->Warning( "jkxQ3Convert: deferred Post fuel jet %d (run jk2-post-fuel-jets)", index );
				continue;
			}
			if ( hasSoundSet ) {
				campaignSoundContext_t audio = { assets, sceneStem, runners.sounds };
				if ( !CollectCampaignAudio( audio, "sound/effects/flamejet_lp.wav", ICARUS_SOUND_DEFAULT, false,
											runner.fuelPulseLoop, true ) ) {
					common->Warning( "jkxQ3Convert: cannot export Post fuel jet %d loop", index );
					return false;
				}
			}
			const idVec3 direction( aim[ 0 ] - runner.origin[ 0 ], aim[ 1 ] - runner.origin[ 1 ],
									aim[ 2 ] - runner.origin[ 2 ] );
			const idMat3 axis = direction.ToAngles( ).ToMat3( );
			memcpy( runner.aimedEffectAxis, axis.ToFloatPtr( ), sizeof( runner.aimedEffectAxis ) );
			runner.fuelPulseDelay  = source.delay;
			runner.fuelPulseJitter = source.jitter;
			runner.fuelPulseLarge  = source.large;
			runners.entries.Append( runner );
			++tubeEffectCount;
			continue;
		}
		if ( hallSteam != NULL ) {
			const int targetIndex = hallSteam->targetEntity;
			float	  aim[ 3 ];
			if ( flags != 1 || entities.Entity( index )->pairCount != 6 ||
				 !MatchPostDeathDonorField( entities, index, "fxFile", "large_steam" ) || !hasRunnerOrigin ||
				 !MatchPostDeathDonorField( entities, index, "target", hallSteam->target ) ||
				 !MatchPostDeathDonorField( entities, targetIndex, "targetname", hallSteam->target ) ||
				 !MatchPostDeathDonorField( entities, targetIndex, "classname",
											targetIndex == 604 ? "waypoint" : "info_notnull" ) ||
				 !entities.Vector( targetIndex, "origin", aim, found ) || !found ) {
				common->Warning( "jkxQ3Convert: invalid Post hall steam source %d", index );
				return false;
			}
			if ( fileSystem->ReadFile( "effects/jk2/post_hall_steam.fx", NULL ) <= 0 ||
				 declManager->FindType( DECL_EFFECT, "effects/jk2/post_hall_steam", false ) == NULL ) {
				common->Warning( "jkxQ3Convert: deferred Post hall steam %d (run jk2-post-hall-steam)", index );
				continue;
			}
			const idVec3 direction( aim[ 0 ] - runner.origin[ 0 ], aim[ 1 ] - runner.origin[ 1 ],
									aim[ 2 ] - runner.origin[ 2 ] );
			const idMat3 axis = direction.ToAngles( ).ToMat3( );
			memcpy( runner.aimedEffectAxis, axis.ToFloatPtr( ), sizeof( runner.aimedEffectAxis ) );
			runner.hallSteam = true;
			runners.entries.Append( runner );
			++hallSteamCount;
			continue;
		}
		if ( walkwayExplosion != NULL ) {
			const char *effectFile = walkwayExplosion->nativeEffect == 3
										 ? "effects/jk2/thermal_explosion.fx"
										 : POST_HALL_EXPLOSIONS[ walkwayExplosion->nativeEffect ];
			idStr		effectDecl = effectFile;
			effectDecl.StripFileExtension( );
			if ( classname == NULL || !entities.Equal( *classname, "fx_runner" ) ||
				 flags != ( idStr::Icmpn( runner.targetName, "generator_explosion", 19 ) == 0 ? 3 : 2 ) || count != 1 ||
				 runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
				 runner.scriptTargetName[ 0 ] != '\0' || entities.Entity( index )->pairCount != 5 ||
				 strcmp( runner.targetName, walkwayExplosion->alias ) != 0 ||
				 !MatchPostDeathDonorField( entities, index, "fxFile", walkwayExplosion->sourceEffect ) ||
				 !hasRunnerOrigin ) {
				common->Warning( "jkxQ3Convert: invalid Post hall explosion %d", index );
				return false;
			}
			if ( fileSystem->ReadFile( effectFile, NULL ) <= 0 ||
				 declManager->FindType( DECL_EFFECT, effectDecl.c_str( ), false ) == NULL ) {
				common->Warning( "jkxQ3Convert: missing Post hall explosion %d (run jk2-post-hall-explosions)", index );
				if ( baseExitStem != NULL ) {
					return false;
				}
				continue;
			}
			idStr::Copynz( runner.walkwayExplosion, effectDecl.c_str( ), sizeof( runner.walkwayExplosion ) );
			runners.entries.Append( runner );
			++usableCount;
			continue;
		}
		if ( coolantSteam || tubeBurst ) {
			const entityString_t *effect = entities.Find( index, "fxFile" );
			const bool			  jet	 = effect != NULL && entities.Equal( *effect, "pressurized_steam" );
			char				  target[ 64 ];
			const bool	validEffect = effect != NULL && ( tubeBurst ? entities.Equal( *effect, "blueSparks" )
																	: jet || entities.Equal( *effect, "env/coolant" ) );
			const char			 *bundle =
				tubeBurst ? "effects/jk2/base_tube_burst.fx"
						  : ( jet ? "effects/jk2/base_pressurized_steam.fx" : "effects/jk2/base_coolant.fx" );
			if ( !validEffect || flags != ( tubeBurst ? 2 : ( jet ? 0 : 1 ) ) ||
				 entities.Entity( index )->pairCount != ( jet ? 5 : 6 ) ||
				 !RunnerText( entities, index, "target", target, sizeof( target ) ) || target[ 0 ] == '\0' ||
				 ( tubeBurst && entities.Find( index, "origin" ) == NULL ) ||
				 fileSystem->ReadFile( bundle, NULL ) <= 0 ||
				 ( tubeBurst && declManager->FindType( DECL_EFFECT, "effects/jk2/base_tube_burst", false ) == NULL ) ) {
				common->Warning( "jkxQ3Convert: deferred aimed effect %d (unsupported settings or missing bundle)",
								 index );
				continue;
			}
			int targetIndex = -1;
			for ( int i = 0; i < entities.Count( ); ++i ) {
				const uint64_t charge = uint64_t( entities.Entity( i )->pairCount ) + 1;
				if ( charge > work ) {
					return false;
				}
				work -= charge;
				const entityString_t *name = entities.Find( i, "targetname" );
				if ( name != NULL && entities.Equal( *name, target ) ) {
					if ( targetIndex >= 0 ) {
						targetIndex = -1;
						break;
					}
					targetIndex = i;
				}
			}
			float				  aim[ 3 ];
			const entityString_t *targetClass = entities.Find( targetIndex, "classname" );
			if ( targetClass == NULL ||
				 !entities.Equal( *targetClass, tubeBurst ? "target_position" : "info_notnull" ) ||
				 !entities.Vector( targetIndex, "origin", aim, found ) || !found ) {
				common->Warning( "jkxQ3Convert: invalid aimed effect %d target '%s'", index, target );
				return false;
			}
			idVec3 direction( aim[ 0 ] - runner.origin[ 0 ], aim[ 1 ] - runner.origin[ 1 ],
							  aim[ 2 ] - runner.origin[ 2 ] );
			if ( direction.Normalize( ) == 0.0f ) {
				common->Warning( "jkxQ3Convert: aimed effect %d has a zero aim vector", index );
				return false;
			}
			const idMat3 axis = direction.ToAngles( ).ToMat3( );
			memcpy( runner.aimedEffectAxis, axis.ToFloatPtr( ), sizeof( runner.aimedEffectAxis ) );
			runner.tubeBurst = tubeBurst;
			if ( tubeBurst ) {
				++tubeEffectCount;
			} else {
				runner.coolantSteam		   = jet ? 2 : 1;
				runner.coolantSteamStartOn = flags == 0;
				++coolantSteamCount;
			}
			runners.entries.Append( runner );
			continue;
		}
		if ( walkwayTrail ) {
			idVec3 direction;
			if ( flags != 0 || entities.Entity( index )->pairCount != ( generatorTrail ? 5 : 4 ) || count != 1 ||
				 runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
				 runner.scriptTargetName[ 0 ] != '\0' || !hasRunnerOrigin ||
				 !ReadSourceEffectAim( entities, sourceTargets, index, work, runner.origin, runner.walkwayTrailAim,
									   direction ) ) {
				common->Warning( "jkxQ3Convert: invalid Post hall trail source or aim point" );
				return false;
			}
			const char *trailEffect =
				generatorTrail ? "effects/jk2/post_generator_trail" : "effects/jk2/post_hall_trail";
			const idDecl *trailDecl	  = declManager->FindType( DECL_EFFECT, trailEffect, false );
			if ( fileSystem->ReadFile( va( "%s.fx", trailEffect ), NULL ) > 0 && trailDecl != NULL &&
				 trailDecl->GetState( ) != DS_DEFAULTED ) {
				runner.walkwayTrailEffect = trailEffect;
			} else {
				common->Warning( "jkxQ3Convert: Post hall trail visuals require jk2-post-hall-trail" );
				if ( baseExitStem != NULL ) {
					return false;
				}
			}
			runner.walkwayTrail = true;
			runners.entries.Append( runner );
			++usableCount;
			common->Printf( "jkxQ3Convert: bound Post hall trail with visual=%d\n",
							int( runner.walkwayTrailEffect != NULL ) );
			continue;
		}
		if ( coreBeam ) {
			const entityString_t *effect = entities.Find( index, "fxFile" );
			float				  aim[ 3 ];
			idVec3				  direction;
			if ( flags != 1 || entities.Entity( index )->pairCount != 6 || !hasRunnerOrigin || effect == NULL ||
				 !entities.Equal( *effect, "env/beam" ) ||
				 !ReadSourceEffectAim( entities, sourceTargets, index, work, runner.origin, aim, direction ) ) {
				common->Warning( "jkxQ3Convert: invalid Post chamber core effect %d", index );
				return false;
			}
			if ( fileSystem->ReadFile( "materials/jk2/core_beam.mtr", NULL ) <= 0 ||
				 fileSystem->ReadFile( "textures/jk2/core_beam.jpg", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred Post chamber core effect (run jk2-post-core-beam)" );
				continue;
			}
			// Raven FX_ORG2_FROM_TRACE traces along the authored direction for WORLD_SIZE.
			const float FX_MAX_TRACE_DIST	= 131072.0f;
			runner.coreBeam					= true;
			runner.fixedBeam				= true;
			runner.fixedBeamWait			= 200;
			for ( int axis = 0; axis < 3; ++axis ) {
				runner.fixedBeamEndpoint[ axis ] = runner.origin[ axis ] + direction[ axis ] * FX_MAX_TRACE_DIST;
			}
			runners.entries.Append( runner );
			++fixedBeamCount;
			continue;
		}
		if ( mouseBolt ) {
			const entityString_t *effect   = entities.Find( index, "fxFile" );
			constexpr int		  startOff = 1;
			idVec3				  direction;
			if ( flags != startOff || entities.Entity( index )->pairCount != 6 || !hasRunnerOrigin || effect == NULL ||
				 !entities.Equal( *effect, "env/kejim_bolts" ) ||
				 !ReadSourceEffectAim( entities, sourceTargets, index, work, runner.origin, runner.fixedBeamEndpoint,
									   direction ) ||
				 fileSystem->ReadFile( "materials/jk2/core_beam.mtr", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: invalid Base mouse bolt entity %d or missing core beam asset", index );
				return false;
			}
			campaignSoundContext_t sounds = { assets, sceneStem, runners.sounds };
			for ( int i = 0; i < 3; ++i ) {
				const char *sample = va( "sound/effects/green_lightning%d.mp3", i + 1 );
				if ( !CollectCampaignAudio( sounds, sample, ICARUS_SOUND_ATTENUATED, false,
											runner.mouseBoltSounds[ i ] ) ) {
					common->Warning( "jkxQ3Convert: missing Base mouse bolt cue '%s'", sample );
					return false;
				}
			}
			runner.fixedBeam	 = true;
			runner.mouseBolt	 = true;
			runner.fixedBeamWait = 200; // Raven SP_fx_runner default.
			runners.entries.Append( runner );
			++fixedBeamCount;
			continue;
		}
		if ( electricalBeam ) {
			const entityString_t *effect = entities.Find( index, "fxFile" );
			const bool			  wide	 = effect != NULL && entities.Equal( *effect, "env/huge_lightning" );
			float				  random = 0.0f;
			idVec3				  direction;
			if ( !hasRunnerOrigin || ( flags != 0 && flags != 1 ) || effect == NULL ||
				 ( !wide && !entities.Equal( *effect, "env/electricity" ) ) ||
				 !entities.Scalar( index, "random", random, found ) || random < 0 || random > 10000 ||
				 !ReadSourceEffectAim( entities, sourceTargets, index, work, runner.origin, runner.fixedBeamEndpoint,
									   direction ) ) {
				common->Warning( "jkxQ3Convert: invalid generator electrical effect %d", index );
				return false;
			}
			runner.fixedBeam		  = true;
			runner.electricalBeam	  = true;
			runner.electricalBeamWide = wide;
			runner.inactive			  = flags == 1;
			runner.fixedBeamWait	  = runner.delay > 0 ? int( runner.delay ) : 200;
			runner.fixedBeamRandom	  = int( random );
			runners.entries.Append( runner );
			++fixedBeamCount;
			continue;
		}
		if ( sourceBeam ) {
			char  endpoint[ 128 ];
			float damage   = 0;
			float random   = 0;
			float duration = 0;
			if ( flags != 1 || runner.targetName[ 0 ] == '\0' || runner.delay != 0 || runner.wait < 0 ||
				 entities.Find( index, "origin" ) == NULL || entities.Find( index, "fxFile" ) != NULL ||
				 entities.Find( index, "fxFile2" ) != NULL || !entities.Scalar( index, "damage", damage, found ) ||
				 damage < 0 || damage > 10000 || damage != float( int( damage ) ) ||
				 !entities.Scalar( index, "random", random, found ) || random < 0 || random > runner.wait ||
				 !entities.Scalar( index, "duration", duration, found ) || duration < -1 || duration > 600 ||
				 !RunnerText( entities, index, "target", endpoint, sizeof( endpoint ) ) || endpoint[ 0 ] == '\0' ||
				 fileSystem->ReadFile( "materials/jk2/target_beam.mtr", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred source beam %d (unsupported settings or missing beam asset)",
								 index );
				continue;
			}
			int targetIndex = -1;
			for ( int i = 0; i < entities.Count( ); ++i ) {
				const uint64_t charge = uint64_t( entities.Entity( i )->pairCount ) + 1;
				if ( charge > work ) {
					return false;
				}
				work -= charge;
				const entityString_t *name = entities.Find( i, "targetname" );
				if ( name != NULL && entities.Equal( *name, endpoint ) ) {
					if ( targetIndex >= 0 ) {
						targetIndex = -1;
						break;
					}
					targetIndex = i;
				}
			}
			const entityString_t *targetClass = entities.Find( targetIndex, "classname" );
			const kejimBeamTrain_t *movingTarget = KejimBeamTrain( targetIndex );
			if ( movingTarget != NULL && targetClass != NULL && entities.Equal( *targetClass, "func_train" ) &&
				 strcmp( endpoint, movingTarget->alias ) == 0 ) {
				idStr::Copynz( runner.movingBeamTarget, endpoint, sizeof( runner.movingBeamTarget ) );
			} else if ( targetClass == NULL || !entities.Equal( *targetClass, "info_null" ) ||
						!entities.Vector( targetIndex, "origin", runner.fixedBeamEndpoint, found ) || !found ) {
				common->Warning( "jkxQ3Convert: deferred source beam %d endpoint '%s' (unsupported target)", index,
								 endpoint );
				continue;
			}
			runner.fixedBeam	   = true;
			runner.fixedBeamDamage = int( damage );
			runner.fixedBeamWait   = int( runner.wait * 1000.0f + 0.5f );
			runner.fixedBeamRandom = int( random * 1000.0f + 0.5f );
			runners.entries.Append( runner );
			if ( runner.movingBeamTarget[ 0 ] == '\0' ) {
				++fixedBeamCount;
			} else {
				++movingBeamCount;
			}
			continue;
		}
		if ( cameraTrackCorner ) {
			const bool	first = index == 1655;
			const char *next  = first ? "fyyar_pan_track2" : "";
			if ( flags != 0 || callback[ 0 ] != '\0' || runner.delay != 0.0f || runner.wait != 0.0f ||
				 entities.Entity( index )->pairCount != ( first ? 4 : 3 ) ||
				 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
				 strcmp( runner.relayTarget, next ) != 0 || !hasRunnerOrigin ) {
				common->Warning( "jkxQ3Convert: deferred Base camera track corner %d (unexpected source fields)",
								 index );
				continue;
			}
			runner.cameraTrackCorner = true;
			runners.entries.Append( runner );
			continue;
		}
		if ( refTag ) {
			if ( runner.targetName[ 0 ] == '\0' || flags != 0 || callback[ 0 ] != '\0' ) {
				common->Warning( "jkxQ3Convert: deferred ref_tag entity %d (unsupported name or flags)", index );
				continue;
			}
			runner.referenceTag = true;
			char focus[ 128 ];
			if ( !RunnerText( entities, index, "target", focus, sizeof( focus ) ) ) {
				return false;
			}
			for ( int i = 0; focus[ 0 ] != '\0' && i < entities.Count( ); ++i ) {
				const uint64_t charge = uint64_t( entities.Entity( i )->pairCount ) + 1;
				if ( charge > work ) {
					return false;
				}
				work -= charge;
				const entityString_t *name = entities.Find( i, "targetname" );
				if ( name == NULL || !entities.Equal( *name, focus ) ) {
					continue;
				}
				float position[ 3 ];
				if ( entities.Vector( i, "origin", position, found ) && found ) {
					const idVec3 direction( position[ 0 ] - runner.origin[ 0 ], position[ 1 ] - runner.origin[ 1 ],
											position[ 2 ] - runner.origin[ 2 ] );
					if ( direction.LengthSqr( ) > 0.0f ) {
						const idMat3 axis = direction.ToAngles( ).ToMat3( );
						memcpy( runner.cameraAxis, axis.ToFloatPtr( ), sizeof( runner.cameraAxis ) );
						runner.cameraTag = true;
					}
				}
				break;
			}
			runners.entries.Append( runner );
			continue;
		}
		if ( navGoalSize != 0 ) {
			if ( runner.targetName[ 0 ] == '\0' || flags > 1 || callback[ 0 ] != '\0' ||
				 !entities.Scalar( index, "radius", runner.navGoalRadius, found ) || runner.navGoalRadius < 0 ||
				 runner.navGoalRadius > 4096 || ( navGoalSize != 16 && runner.navGoalRadius != 0 ) ) {
				common->Warning( "jkxQ3Convert: deferred navgoal entity %d (invalid name, radius or flags)", index );
				continue;
			}
			runner.navGoalSize	  = navGoalSize;
			runner.navGoalSolidOK = int( flags ) == 1;
			runners.entries.Append( runner );
			++navGoalCount;
			continue;
		}
		runner.inactive = !counter && ( int( flags ) & 128 ) != 0;
		if ( sourceGlass ) {
			char	   sourceModel[ 32 ];
			int		   glassModel;
			bspModel_t model;
			float	   health		   = 0.0f;
			const int  glassScriptOnly = 1;
			if ( ( flags != 0 && flags != glassScriptOnly ) || !entities.Scalar( index, "health", health, found ) ||
				 health < 0.0f || health > 1000000.0f || health != float( int( health ) ) ||
				 !RunnerText( entities, index, "model", sourceModel, sizeof( sourceModel ) ) ||
				 sourceModel[ 0 ] != '*' ||
				 !ModelIndex( sourceModel + 1, bsp.RecordCount( LUMP_MODELS ), glassModel ) || glassModel == 0 ||
				 !bsp.ReadModel( glassModel, model ) || model.brushCount != 1 || model.surfaceCount <= 0 ||
				 model.surfaceCount > 64 || model.firstSurface < 0 ||
				 model.firstSurface > bsp.RecordCount( LUMP_SURFACES ) - model.surfaceCount ) {
				common->Warning( "jkxQ3Convert: deferred glass %d (unsupported model or entity fields)", index );
				continue;
			}
			// Retail glass brushes can also carry colored displays and solid trim.
			// Their face materials go through the normal inline model exporter.
			campaignSoundContext_t soundContext = { assets, sceneStem, runners.sounds };
			if ( !CollectCampaignSound( "sound/effects/glassbreak1.wav", 0, ICARUS_SOUND_ATTENUATED,
										runner.breakableSound, &soundContext ) ) {
				common->Warning( "jkxQ3Convert: deferred glass %d (missing break sound)", index );
				continue;
			}
			runner.usableModel	   = glassModel;
			runner.externalBrushClip = true;
			runner.breakable	   = true;
			runner.breakableGlass  = true;
			runner.breakableHealth	 = health == 0.0f && flags == 0 ? 1 : int( health );
			runners.entries.Append( runner );
			++usableCount;
			continue;
		}
		if ( dangerBlock ) {
			char	   modelName[ 32 ];
			bspModel_t model;
			char	  *end;
			if ( flags != 0 || count != 1 || runner.wait != 0 || runner.delay != 0 ||
				 idStr::Icmpn( runner.scriptTargetName, "block", 5 ) != 0 || entities.Find( index, "origin" ) == NULL ||
				 entities.Find( index, "angles" ) != NULL || entities.Find( index, "angle" ) != NULL ||
				 entities.Find( index, "speed" ) != NULL || entities.Find( index, "model2" ) != NULL ||
				 entities.Find( index, "target" ) != NULL ||
				 !RunnerText( entities, index, "model", modelName, sizeof( modelName ) ) || modelName[ 0 ] != '*' ) {
				common->Warning( "jkxQ3Convert: invalid Base danger block %d", index );
				return false;
			}
			const long modelIndex = strtol( modelName + 1, &end, 10 );
			if ( *end != '\0' || modelIndex <= 0 || modelIndex >= bsp.RecordCount( LUMP_MODELS ) ||
				 !bsp.ReadModel( int( modelIndex ), model ) || model.brushCount <= 0 || model.surfaceCount <= 0 ) {
				common->Warning( "jkxQ3Convert: invalid Base danger block %d brush model", index );
				return false;
			}
			for ( int slot = 0; slot < 3; ++slot ) {
				float value = 0.0f;
				if ( !entities.Scalar( index, va( "parm%d", slot + 1 ), value, found ) || !found ||
					 !( value >= -32.0f && value <= 192.0f ) || value != float( int( value ) ) ) {
					common->Warning( "jkxQ3Convert: invalid Base danger block %d parameter %d", index, slot + 1 );
					return false;
				}
				runner.numericParms[ slot ] = int( value );
			}
			if ( !boundDangerBlockScript ) {
				const char *const	path = "scripts/kejim_base/block_move.ibi";
				assetReference_t	reference;
				icarusView_t		script;
				icarusTranslation_t result = { };
				translated.Clear( false );
				if ( !assets.Find( path, reference ) || !assets.Read( reference, bytes, 4096 ) ||
					 !script.Open( bytes.Ptr( ), bytes.Num( ) ) || script.Count( ) > 64 ||
					 !WriteIcarusScript( script, "danger_block_move", &translated, result ) ) {
					common->Warning( "jkxQ3Convert: failed Base danger block callback at opcode %u, byte %d",
									 result.opcode, result.offset );
					return false;
				}
				const uint64_t scriptWork = uint64_t( bytes.Num( ) ) * 3 + assets.Diagnostic( ).references;
				const int	   length	  = translated.Length( );
				if ( scriptWork > work || length > RUNNER_SCRIPT_LIMIT - runners.script.Length( ) ||
					 runners.script.Write( translated.GetDataPtr( ), length ) != length ) {
					return false;
				}
				work -= scriptWork;
				boundDangerBlockScript = true;
			}
			runner.scriptedMover	= true;
			runner.moverUseCallback = true;
			runner.usableModel		= int( modelIndex );
			runner.numericParmCount = 3;
			idStr::Copynz( runner.sourceScript, "scripts/kejim_base/block_move.ibi", sizeof( runner.sourceScript ) );
			runners.entries.Append( runner );
			++usableCount;
			++dangerBlockCount;
			continue;
		}
		if ( usable && index == 189 && sourceModel != NULL && entities.Equal( *sourceModel, "*73" ) ) {
			const entityString_t *target = entities.Find( index, "target" );
			float				  health;
			if ( target == NULL || !entities.Equal( *target, "trig_field2" ) ||
				 entities.Entity( index )->pairCount != 4 || !entities.Scalar( index, "health", health, found ) ||
				 !found || health != 1 || !ReadShotSwitch( bsp, 73, runner ) ) {
				common->Warning( "jkxQ3Convert: invalid Base shot-only field switch" );
				return false;
			}
			runner.shotSwitch = true;
			idStr::Copynz( runner.relayTarget, "trig_field2", sizeof( runner.relayTarget ) );
			runners.entries.Append( runner );
			++usableCount;
			continue;
		}
		if ( usable && strcmp( runner.targetName, "block_jan" ) == 0 ) {
			char		modelName[ 32 ];
			int			modelIndex;
			bspModel_t	model;
			bspBrush_t	brush;
			bspShader_t shader;
			if ( flags != 1 || entities.Entity( index )->pairCount != 4 ||
				 !RunnerText( entities, index, "model", modelName, sizeof( modelName ) ) || modelName[ 0 ] != '*' ||
				 !ModelIndex( modelName + 1, bsp.RecordCount( LUMP_MODELS ), modelIndex ) || modelIndex == 0 ||
				 !bsp.ReadModel( modelIndex, model ) || model.surfaceCount != 0 || model.brushCount != 1 ||
				 !bsp.ReadBrush( model.firstBrush, brush ) || brush.sideCount != 6 ||
				 !bsp.ReadShader( brush.shader, shader ) ||
				 strcmp( shader.name, "textures/system/do_not_enter" ) != 0 ||
				 shader.contents !=
					 ( raven::CONTENTS_BOTCLIP | raven::CONTENTS_DETAIL | raven::CONTENTS_TRANSLUCENT ) ) {
				common->Warning( "jkxQ3Convert: cannot export Jan navigation obstacle %d (source contract)", index );
				return false;
			}
			for ( int i = 0; i < brush.sideCount; ++i ) {
				bspBrushSide_t side;
				if ( !bsp.ReadBrushSide( brush.firstSide + i, side ) || side.shader != brush.shader ) {
					common->Warning( "jkxQ3Convert: Jan navigation obstacle %d has unexpected brush sides", index );
					return false;
				}
			}
			runner.navigationObstacleModel = modelIndex;
			runners.entries.Append( runner );
			continue;
		}
		if ( breakable && index == 138 && strcmp( runner.targetName, "aim_at_door" ) == 0 ) {
			char		modelName[ 32 ];
			float		health;
			bspModel_t	model;
			bspBrush_t	brush;
			bspShader_t shader;
			if ( flags != 1 || entities.Entity( index )->pairCount != 6 || runner.scriptTargetName[ 0 ] != '\0' ||
				 callback[ 0 ] != '\0' || !hasRunnerOrigin || !entities.Scalar( index, "health", health, found ) ||
				 !found || health != 75 || !RunnerText( entities, index, "model", modelName, sizeof( modelName ) ) ||
				 strcmp( modelName, "*52" ) != 0 || !bsp.ReadModel( 52, model ) || model.surfaceCount != 0 ||
				 model.brushCount != 1 || !bsp.ReadBrush( model.firstBrush, brush ) || brush.sideCount != 6 ||
				 !bsp.ReadShader( brush.shader, shader ) || idStr::Icmp( shader.name, "textures/system/nodraw" ) != 0 ||
				 shader.contents != raven::CONTENTS_TRANSLUCENT ||
				 shader.surfaceFlags != ( raven::SURF_NODRAW | raven::SURF_NOMARKS ) ) {
				common->Warning( "jkxQ3Convert: invalid Post door aim prop %d (source contract)", index );
				return false;
			}
			const float bounds[ 2 ][ 3 ] = { { -8, -8, -4 }, { 8, 8, 12 } };
			for ( int i = 0; i < 6; ++i ) {
				const int	   axis		= i / 2;
				const bool	   positive = ( i & 1 ) != 0;
				bspBrushSide_t side;
				bspPlane_t	   plane;
				if ( model.minimum[ axis ] != bounds[ 0 ][ axis ] || model.maximum[ axis ] != bounds[ 1 ][ axis ] ||
					 !bsp.ReadBrushSide( brush.firstSide + i, side ) || side.shader != brush.shader ||
					 side.surface != -1 || !bsp.ReadPlane( side.plane, plane ) ||
					 plane.distance != ( positive ? bounds[ 1 ][ axis ] : -bounds[ 0 ][ axis ] ) ) {
					common->Warning( "jkxQ3Convert: invalid Post door aim prop %d brush side %d", index, i );
					return false;
				}
				for ( int component = 0; component < 3; ++component ) {
					if ( plane.normal[ component ] != ( component == axis ? ( positive ? 1 : -1 ) : 0 ) ) {
						common->Warning( "jkxQ3Convert: invalid Post door aim prop %d brush normal %d", index, i );
						return false;
					}
				}
			}
			// The authored nodraw volume supplies an aim origin but is absent from Raven movement and shot masks.
			runner.aimPropModel = 52;
			runners.entries.Append( runner );
			++usableCount;
			continue;
		}
		if ( usable || door || breakable || scriptedMover || forceField ) {
			const char *scriptTarget = runner.scriptTargetName;
			const bool	towerPedestal	  = scriptedMover && index == 86 && strcmp( scriptTarget, "tower" ) == 0;
			const bool	towerElevator	  = scriptedMover && index == 378 && strcmp( scriptTarget, "elevator" ) == 0;
			const bool	towerMover		  = towerPedestal || towerElevator;
			const int	sourceCrusherFlag = 8;
			const bool	hologramIdle = idStr::Icmp( scriptTarget, "mon_mothma_idle" ) == 0;
			const bool	hologramBack = idStr::Icmp( scriptTarget, "mon_mothma_back" ) == 0;
			const bool	hologram =
				usable && !frameStatic &&
				( hologramIdle || hologramBack || idStr::Icmp( scriptTarget, "mon_mothma_talking" ) == 0 ||
				  idStr::Icmp( scriptTarget, "mon_mothma_talking2" ) == 0 ||
				  idStr::Icmp( scriptTarget, "mon_mothma_fadein" ) == 0 ||
				  idStr::Icmp( scriptTarget, "mon_mothma_fadeout" ) == 0 );
			const bool laserBreakable = breakable && flags == 1 &&
										( ( index == 145 && strcmp( runner.targetName, "laser_window" ) == 0 ) ||
										  ( index == 158 && strcmp( runner.targetName, "door_corner" ) == 0 ) ||
										  ( index == 163 && strcmp( runner.targetName, "laser_border3" ) == 0 ) ||
										  ( index == 164 && strcmp( runner.targetName, "laser_border2" ) == 0 ) ||
										  ( index == 165 && strcmp( runner.targetName, "laser_border1" ) == 0 ) );
			const bool walkwaySupport =
				breakable && flags == 1 && index == 1 && strcmp( runner.targetName, "walkway2" ) == 0;
			const bool hallwaySkin =
				breakable && flags == 1 && index == 1772 && strcmp( runner.targetName, "bhall_brake" ) == 0;
			const postWalkwayBrush_t *walkway =
				breakable || usable ? PostWalkwayBrush( index, runner.targetName, usable ) : NULL;
			const bool brokenPipes =
				usable && index >= 13 && index <= 15 && strcmp( runner.targetName, "broken_pipes" ) == 0;
			const bool walkwayFloor			   = walkway != NULL && !walkway->replacement;
			const bool walkwayHall2b		   = breakable && index == 1781 && IsKejimPostExit( entities );
			const bool walkwayChunk			   = breakable && index == 1780 && IsKejimPostExit( entities ) &&
												 strcmp( runner.targetName, "hall2_chunk1" ) == 0;
			const bool activationOnlyBreakable =
				laserBreakable || walkwaySupport || hallwaySkin || walkwayFloor || walkwayHall2b || walkwayChunk;
			constexpr int thinBreakableFlag = 8;
			const bool	  thinBreakable		= breakable && ( int( flags ) & thinBreakableFlag ) != 0;
			const int	  breakableFlags =
				walkwayFloor
					? walkway->flags
					: ( activationOnlyBreakable ? 1 : 32 | thinBreakableFlag ); // Raven INVINCIBLE or HEAVY_WEAP.
			const bool generatorSwitch =
				usable && index == 234 && flags == 64 && entities.Find( index, "target" ) != NULL;
			const bool securityToggleReceiver = usable && flags == 1 &&
												( strcmp( runner.targetName, "toggle_panel1_off" ) == 0 ||
												  strcmp( runner.targetName, "toggle_panel2_off" ) == 0 );
			const bool securityToggleSwitch	  = usable && flags == 64 &&
												( strcmp( runner.targetName, "toggle_panel1_on" ) == 0 ||
												  strcmp( runner.targetName, "toggle_panel2_on" ) == 0 );
			const bool unnamedStaticUsable	  = usable && flags == 0 && callback[ 0 ] == '\0' &&
												entities.Find( index, "target" ) == NULL &&
												entities.Find( index, "endframe" ) == NULL;
			char	   monitorTarget[ 128 ];
			const bool securityMonitor =
				usable && index == 52 && flags == ( 8 | 64 ) && haveSecurityBundle &&
				RunnerText( entities, index, "target", monitorTarget, sizeof( monitorTarget ) ) &&
				idStr::Icmp( monitorTarget, "sec_cam1" ) == 0;
			const bool mouseSwitch = usable && index == 81 && flags == 64 && strcmp( runner.targetName, "poot1" ) == 0;
			const char *comboColor	= !usable		 ? NULL
									  : index == 266 ? "red"
									  : index == 935 ? "blue"
									  : index == 937 ? "green"
													 : NULL;
			const bool	comboSwitch = comboColor != NULL && flags == ( 8 | 64 ); // ALWAYS_ON | PLAYER_USE.
			const int  supplyIndex = index == 1605 ? 1 : index == 1611 ? 2 : index == 1617 ? 3 : index == 1623 ? 4 : 0;
			const int  supplyFlags = 32 | 64; // Raven GOODIE and PLAYER_USE.
			const bool supplyDoor  = door && supplyIndex != 0 && flags == supplyFlags;
			constexpr int startOffForceField = 1 | 16;
			const int	  usableFlags		 = usable && flags == startOffForceField ? startOffForceField
											   : comboSwitch || securityMonitor		 ? ( 8 | 64 )
											   : generatorSwitch || mouseSwitch || securityToggleSwitch ? 64
																										: 1;
			char modelName[ 32 ];
			if ( ( int( flags ) &
				   ~( door ? doorStartOpen | doorCrusher | doorLocked | doorToggle | ( supplyDoor ? supplyFlags : 0 )
						   : ( breakable	? breakableFlags
							   : towerMover ? sourceCrusherFlag
											: usableFlags ) ) ) != 0 ||
				 ( frameStatic && flags != 0 ) || ( !usable && callback[ 0 ] != '\0' ) ||
				 ( usable && !generatorSwitch && !securityMonitor && !unnamedStaticUsable &&
				   runner.targetName[ 0 ] == '\0' && runner.scriptTargetName[ 0 ] == '\0' ) ||
				 ( !scriptedMover && !hologram && !walkwayHall2b &&
				   ( runner.origin[ 0 ] != 0 || runner.origin[ 1 ] != 0 || runner.origin[ 2 ] != 0 ) ) ||
				 ( !breakable && entities.Find( index, "health" ) != NULL ) ||
				 !RunnerText( entities, index, "model", modelName, sizeof( modelName ) ) || modelName[ 0 ] != '*' ) {
				common->Warning( "jkxQ3Convert: deferred usable entity %d (unsupported source fields)", index );
				continue;
			}
			char	  *end;
			const long modelIndex = strtol( modelName + 1, &end, 10 );
			bspModel_t model;
			if ( modelIndex <= 0 || modelIndex >= bsp.RecordCount( LUMP_MODELS ) || *end != '\0' ||
				 !bsp.ReadModel( int( modelIndex ), model ) ||
				 ( !examinerMover && !radarDishClip && !comboSwitch && model.surfaceCount <= 0 &&
				   !( walkwayFloor && walkway->surfaceCount == 0 ) && !( brokenPipes && index == 13 ) ) ||
				 ( model.brushCount == 0 && !usable && !hallwaySkin && !thinBreakable ) ) {
				common->Warning( "jkxQ3Convert: deferred usable entity %d (invalid brush model)", index );
				continue;
			}
			const bool brushlessShield = usable && flags == startOffForceField && IsBrushlessForceField( bsp, model );
			if ( usable && flags == startOffForceField && !brushlessShield ) {
				continue;
			}
			if ( brushlessShield ) {
				runner.projectileShield = true;
				runner.inactive			= true;
				runner.usableModel		= int( modelIndex );
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			if ( brokenPipes ) {
				const bool clipOnly	 = index == 13;
				const bool startsOff = index != 14;
				if ( modelIndex != index - 8 || flags != int( startsOff ) ||
					 entities.Entity( index )->pairCount != ( startsOff ? 4 : 3 ) ||
					 model.firstSurface != ( index == 15 ? 13151 : 13147 ) ||
					 model.surfaceCount != ( clipOnly	   ? 0
											 : index == 14 ? 4
														   : 2 ) ||
					 model.firstBrush != ( clipOnly ? 6142 : 6143 ) || model.brushCount != int( clipOnly ) ) {
					common->Warning( "jkxQ3Convert: invalid Post broken pipes model %d", index );
					return false;
				}
				if ( clipOnly ) {
					bspBrush_t	brush;
					bspShader_t shader;
					if ( work == 0 || !bsp.ReadBrush( model.firstBrush, brush ) || brush.sideCount != 6 ||
						 !bsp.ReadShader( brush.shader, shader ) ||
						 strcmp( shader.name, "textures/system/clip" ) != 0 ||
						 shader.contents != ( raven::CONTENTS_TRANSLUCENT | raven::CONTENTS_PLAYERCLIP |
											  raven::CONTENTS_MONSTERCLIP ) ) {
						common->Warning( "jkxQ3Convert: invalid Post broken pipes actor clip" );
						return false;
					}
					--work;
					runner.toggleActorClipModel = int( modelIndex );
					runner.inactive				= startsOff;
					runners.entries.Append( runner );
					++usableCount;
					continue;
				}
			}
			if ( walkway != NULL ) {
				if ( flags != walkway->flags || modelIndex != walkway->model ||
					 model.firstSurface != walkway->firstSurface || model.surfaceCount != walkway->surfaceCount ||
					 model.firstBrush != walkway->firstBrush || model.brushCount != walkway->brushCount ||
					 entities.Entity( index )->pairCount != 4 || uint64_t( model.brushCount ) > work ) {
					common->Warning( "jkxQ3Convert: invalid Post first walkway source brush %d", index );
					return false;
				}
				work -= uint64_t( model.brushCount );
				const bool collisionFree = model.surfaceCount == 0;
				for ( int brushIndex = 0; brushIndex < model.brushCount; ++brushIndex ) {
					bspBrush_t	brush;
					bspShader_t shader;
					if ( !bsp.ReadBrush( model.firstBrush + brushIndex, brush ) ||
						 !bsp.ReadShader( brush.shader, shader ) ||
						 ( collisionFree ? shader.contents != raven::CONTENTS_TRANSLUCENT || brush.sideCount != 12 ||
											   strcmp( shader.name, "textures/system/nodraw" ) != 0
										 : shader.contents != ( raven::CONTENTS_SOLID | raven::CONTENTS_OPAQUE ) ) ) {
						common->Warning( "jkxQ3Convert: unverified Post first walkway collision %d", index );
						return false;
					}
				}
				if ( collisionFree ) {
					// Keep the authored USE receiver without turning a translucent-only brush into solid clip.
					runner.noDrawBreakable = true;
					runner.breakable	   = true;
					runners.entries.Append( runner );
					++usableCount;
					continue;
				}
			}
			if ( comboSwitch ) {
				if ( modelIndex != ( index == 266	? 109
									 : index == 935 ? 226
													: 227 ) ||
					 model.brushCount != 1 || model.surfaceCount != 0 || runner.wait != 0.3f ||
					 entities.Entity( index )->pairCount != 6 ||
					 strcmp( runner.targetName, va( "%s_code_panel", comboColor ) ) != 0 ||
					 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
					 strcmp( runner.relayTarget, va( "run_%s_combo", comboColor ) ) != 0 ) {
					common->Warning( "jkxQ3Convert: invalid Post confirmation panel %d", index );
					return false;
				}
				runner.triggerModel		= int( modelIndex );
				runner.alwaysOnUseBrush = true;
				runner.aimUse			= true;
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			runner.usableModel = int( modelIndex );
			if ( usable && firstWalkwayPost ) {
				runner.aimUse				= IsConsoleDigit( runner.targetName ) && callback[ 0 ] != '\0';
				runner.consoleSymbolOverlay = IsConsoleSymbolOverlay( runner.targetName );
			}
			if ( examinerMover ) {
				const entityString_t *model2 = entities.Find( index, "model2" );
				bspBrush_t			  brush;
				bspShader_t			  shader;
				if ( flags != 0 || !hasRunnerOrigin || entities.Entity( index )->pairCount != 5 ||
					 model.surfaceCount != 0 || model.brushCount != 1 || model2 == NULL ||
					 !entities.Equal( *model2, "models/map_objects/kejim/examiner.md3" ) ||
					 !entities.CopyString( *model2, runner.placedSource, sizeof( runner.placedSource ) ) ||
					 !bsp.ReadBrush( model.firstBrush, brush ) || !bsp.ReadShader( brush.shader, shader ) ||
					 strcmp( shader.name, "textures/system/physics_clip" ) != 0 ||
					 ( shader.contents & raven::CONTENTS_SOLID ) == 0 ) {
					common->Warning( "jkxQ3Convert: invalid Base examiner mover %d", index );
					return false;
				}
				for ( int axis = 0; axis < 3; ++axis ) {
					runner.placedScale[ axis ] = 1;
				}
				runner.scriptedMover = true;
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			if ( walkwayHall2b ) {
				bspBrush_t			 brush;
				bspShader_t			 shader;
				campaignRunContext_t context = { assets, work };
				roffClip_t			 clip;
				if ( flags != 1 || entities.Entity( index )->pairCount != 6 ||
					 strcmp( runner.targetName, "hall2b" ) != 0 || strcmp( runner.scriptTargetName, "hall2b" ) != 0 ||
					 !hasRunnerOrigin || modelIndex != 412 || model.firstSurface != 14964 || model.surfaceCount != 4 ||
					 model.firstBrush != 6697 || model.brushCount != 1 || !bsp.ReadBrush( model.firstBrush, brush ) ||
					 brush.sideCount != 12 || !bsp.ReadShader( brush.shader, shader ) ||
					 strcmp( shader.name, "textures/impdetention/black_panel" ) != 0 ||
					 shader.contents != ( raven::CONTENTS_SOLID | raven::CONTENTS_OPAQUE ) ||
					 !LoadCampaignIcarusRun( "scripts/kejim_post/roff/tom_hall2b.rof", bytes, 20 + 60 * 32,
											 &context ) ||
					 !ReadRoffClip( bytes.Ptr( ), bytes.Num( ), clip ) || clip.frameCount != 60 ||
					 clip.milliseconds != 50 ) {
					common->Warning( "jkxQ3Convert: invalid Post hall2b mover, collision or ROFF" );
					return false;
				}
				runner.scriptedMover	= true;
				runner.walkwayRoffBreak = true;
				runner.scriptedRoffs.Append( clip );
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			if ( towerMover ) {
				char		soundSet[ 32 ];
				float		damage;
				bool		haveDamage;
				if ( classname == NULL || !entities.Equal( *classname, "func_static" ) || flags != sourceCrusherFlag ||
					 entities.Entity( index )->pairCount != 7 || runner.targetName[ 0 ] != '\0' || runner.wait != 0 ||
					 runner.delay != 0 || !hasRunnerOrigin || modelIndex != ( towerPedestal ? 35 : 149 ) ||
					 model.brushCount != ( towerPedestal ? 1 : 4 ) ||
					 model.surfaceCount != ( towerPedestal ? 6 : 32 ) ||
					 !RunnerText( entities, index, "soundset", soundSet, sizeof( soundSet ) ) ||
					 strcmp( soundSet, towerPedestal ? "pedestal" : "platform" ) != 0 ||
					 !entities.Scalar( index, "dmg", damage, haveDamage ) || !haveDamage ||
					 damage != ( towerPedestal ? 8.0f : 25.0f ) ) {
					common->Warning( "jkxQ3Convert: invalid Post tower mover %d (source contract)", index );
					return false;
				}
				const char *const	   cueSuffixes[] = { "start.mp3", "move_lp.wav", "stop.mp3" };
				campaignSoundContext_t sounds		 = { assets, sceneStem, runners.sounds };
				for ( int cue = 0; cue < 3; ++cue ) {
					char sample[ 96 ];
					idStr::snPrintf( sample, sizeof( sample ), "sound/movers/platforms/%s_%s", soundSet,
									 cueSuffixes[ cue ] );
					if ( !CollectCampaignAudio( sounds, sample, ICARUS_SOUND_ATTENUATED, false,
												runner.doorSounds[ cue ], cue == 1 ) ) {
						common->Warning( "jkxQ3Convert: missing Post tower sound '%s' on entity %d", sample, index );
						return false;
					}
				}
				runner.doorSoundSet	 = true;
				runner.doorDamage	 = damage;
				runner.scriptedMover = true;
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			if ( forceField ) {
				bspSurface_t surface;
				bspShader_t	 shader;
				if ( model.brushCount != 1 || model.surfaceCount != 6 || ( int( flags ) & ~1 ) != 0 ||
					 !bsp.ReadSurface( model.firstSurface, surface ) || !bsp.ReadShader( surface.shader, shader ) ||
					 idStr::Icmp( shader.name, "textures/kejim/redfield1" ) != 0 ) {
					common->Warning( "jkxQ3Convert: invalid Post force field %d", index );
					return false;
				}
				runner.inactive = ( int( flags ) & 1 ) != 0;
				runner.projectileShield = true;
				if ( coreField ) {
					bspBrush_t brush;
					if ( model.firstBrush != 6268 || model.firstSurface != 13433 ||
						 !bsp.ReadBrush( model.firstBrush, brush ) || brush.sideCount != 11 ||
						 brush.shader != surface.shader ||
						 shader.contents != ( raven::CONTENTS_SOLID | raven::CONTENTS_OPAQUE ) ) {
						common->Warning( "jkxQ3Convert: invalid Post core force-field collision hull" );
						return false;
					}
					runner.canonicalCoreShield = true;
				}
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			if ( cratePart ) {
				const int	crate = crateOffset / 6 + 1;
				const bool	lid	  = crateOffset % 6 == 2;
				const char *alias = va( "%s%d", lid ? "gdoor" : "gshelf", crate );
				if ( !scriptedMover || flags != 0 || runner.targetName[ 0 ] != '\0' ||
					 strcmp( runner.scriptTargetName, alias ) != 0 || entities.Entity( index )->pairCount != 4 ||
					 modelIndex != 335 + crate * 3 + ( lid ? 0 : 1 ) || model.brushCount != 1 ||
					 model.surfaceCount != ( lid ? 6 : 2 ) ) {
					common->Warning( "jkxQ3Convert: deferred Post supply crate part %d (source contract)", index );
					continue;
				}
			}
			if ( usable && index == 279 && idStr::Icmp( runner.targetName, "t360" ) == 0 ) {
				if ( modelIndex != 101 || model.brushCount != 1 || model.surfaceCount != 6 || flags != 0 ||
					 runner.delay != 0 || runner.wait != 0 || callback[ 0 ] != '\0' ||
					 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
					 idStr::Icmp( runner.relayTarget, "od" ) != 0 || entities.Find( index, "target2" ) != NULL ||
					 entities.Find( index, "endframe" ) != NULL ) {
					common->Warning( "jkxQ3Convert: invalid Base bridge relay 279" );
					return false;
				}
				runner.toggleBrushOutput = true;
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			if ( securityToggleSwitch ) {
				if ( callback[ 0 ] != '\0' ||
					 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ) {
					return false;
				}
				runner.playerUseBrush = true;
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			if ( securityMonitor ) {
				if ( modelIndex != 22 || runner.wait != 3 || runner.delay != 0 || callback[ 0 ] != '\0' ||
					 runner.targetName[ 0 ] != '\0' || runner.scriptTargetName[ 0 ] != '\0' ||
					 entities.Entity( index )->pairCount != 5 ) {
					common->Warning( "jkxQ3Convert: invalid Base security monitor %d", index );
					return false;
				}
				idStr::Copynz( runner.relayTarget, monitorTarget, sizeof( runner.relayTarget ) );
				runner.playerUseBrush = true;
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			if ( mouseSwitch ) {
				if ( modelIndex != 26 || model.brushCount != 2 || model.surfaceCount != 7 ||
					 entities.Entity( index )->pairCount != 5 ||
					 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
					 strcmp( runner.relayTarget, "mousie1" ) != 0 ) {
					common->Warning( "jkxQ3Convert: invalid Base mouse-station switch %d", index );
					return false;
				}
				runner.playerUseBrush = true;
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			if ( generatorSwitch ) {
				bspSurface_t surface;
				bspShader_t	 shader;
				if ( modelIndex != 78 || model.brushCount != 1 || model.surfaceCount != 1 ||
					 !bsp.ReadSurface( model.firstSurface, surface ) || !bsp.ReadShader( surface.shader, shader ) ||
					 idStr::Icmp( shader.name, "textures/kejim/keyport" ) != 0 || runner.wait != 0 ||
					 runner.delay != 0 || callback[ 0 ] != '\0' || runner.targetName[ 0 ] != '\0' ||
					 runner.scriptTargetName[ 0 ] != '\0' ||
					 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
					 strcmp( runner.relayTarget, "hurtbrushes_off" ) != 0 ||
					 entities.Find( index, "target2" ) != NULL || entities.Find( index, "endframe" ) != NULL ) {
					common->Warning( "jkxQ3Convert: deferred generator switch %d (unsupported source fields)", index );
					continue;
				}
				runner.playerUseBrush = true;
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			if ( hologram ) {
				const char *expectedShader = "textures/video/mon_mothma";
				if ( hologramIdle ) {
					expectedShader = "textures/video/mon_mothma_idle";
				} else if ( hologramBack ) {
					expectedShader = "textures/video/mon_mothma_back";
				}
				bspSurface_t surface;
				bspShader_t	 shader;
				if ( flags != 0 || runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
					 runner.targetName[ 0 ] != '\0' || entities.Find( index, "origin" ) == NULL ||
					 entities.Find( index, "target" ) != NULL || entities.Find( index, "target2" ) != NULL ||
					 entities.Find( index, "model2" ) != NULL || entities.Find( index, "endframe" ) != NULL ||
					 entities.Find( index, "spawnscript" ) != NULL || entities.Find( index, "deathscript" ) != NULL ||
					 model.surfaceCount != 1 || !bsp.ReadSurface( model.firstSurface, surface ) ||
					 !bsp.ReadShader( surface.shader, shader ) || idStr::Icmp( shader.name, expectedShader ) != 0 ) {
					common->Warning( "jkxQ3Convert: deferred hologram panel %d (unsupported fields or material)",
									 index );
					continue;
				}
				runner.scriptedMover = true;
				runner.hologram		 = true;
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			if ( scriptedMover ) {
				for ( const hallRoffBinding_t &binding : HALL_ROFF_BINDINGS ) {
					if ( index != binding.sourceEntity || strcmp( runner.scriptTargetName, binding.alias ) != 0 ) {
						continue;
					}
					campaignRunContext_t context = { assets, work };
					roffClip_t			 clip;
					if ( classname == NULL || !entities.Equal( *classname, "func_static" ) || flags != 0 ||
						 entities.Entity( index )->pairCount != 4 || runner.targetName[ 0 ] != '\0' ||
						 modelIndex != binding.model || model.brushCount != binding.brushCount ||
						 ( binding.frameCount == 160 && !IsKejimPostExit( entities ) ) ||
						 model.surfaceCount != binding.surfaceCount || !hasRunnerOrigin ||
						 !LoadCampaignIcarusRun( binding.archiveMember, bytes, 20 + ROFF_FRAME_LIMIT * 32, &context ) ||
						 !ReadRoffClip( bytes.Ptr( ), bytes.Num( ), clip ) || clip.frameCount != binding.frameCount ||
						 clip.milliseconds != 50 ) {
						common->Warning( "jkxQ3Convert: invalid Post hallway mover %d or ROFF '%s'", index,
										 binding.archiveMember );
						return false;
					}
					runner.scriptedRoffs.Append( clip );
					break;
				}
			}
			runner.scriptedMover = scriptedMover;
			runner.collisionOnlyMover = radarDishClip;
			// The authored chamber script reveals its digit controls after lowering the core.
			runner.inactive = runner.aimUse || ( int( flags ) & 1 ) != 0;
			if ( usable ) {
				float endFrame = 0;
				if ( !entities.Scalar( index, "endframe", endFrame, found ) ||
					 !( endFrame >= 0 && endFrame <= 65535 ) || endFrame != float( int( endFrame ) ) ) {
					common->Warning( "jkxQ3Convert: deferred usable entity %d (invalid shader end frame)", index );
					continue;
				}
				if ( !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
					 ( ( callback[ 0 ] != '\0' || runner.relayTarget[ 0 ] != '\0' ) &&
					   ( ( endFrame == 0 && !securityToggleReceiver ) || runner.delay != 0 || runner.wait != 0 ||
						 entities.Find( index, "target2" ) != NULL ||
						 entities.Find( index, "deathscript" ) != NULL ) ) ) {
					common->Warning( "jkxQ3Convert: deferred usable entity %d (unsupported callback or output fields)",
									 index );
					continue;
				}
				runner.shaderFrames	  = true;
				runner.shaderEndFrame = int( endFrame );
				runner.securityDisplay = firstWalkwayPost && endFrame == 0 &&
										 ( strcmp( runner.targetName, "display_none" ) == 0 ||
										   strcmp( runner.targetName, "display_green" ) == 0 ||
										   strcmp( runner.targetName, "display_red" ) == 0 ||
										   strcmp( runner.targetName, "display_all" ) == 0 );
			}
			if ( breakable ) {
				if ( laserBreakable ) {
					const int expectedModel = index == 145	 ? 60
											  : index == 158 ? 61
											  : index == 163 ? 63
											  : index == 164 ? 64
															 : 65;
					if ( modelIndex != expectedModel || model.brushCount != 1 ||
						 entities.Find( index, "health" ) != NULL || entities.Find( index, "target" ) != NULL ) {
						common->Warning( "jkxQ3Convert: deferred laser breakable %d (unsupported source fields)",
										 index );
						continue;
					}
				}
				if ( ( walkwaySupport || hallwaySkin ) &&
					 ( modelIndex != ( walkwaySupport ? 1 : 404 ) ||
					   model.firstSurface != ( walkwaySupport ? 13141 : 14875 ) ||
					   model.surfaceCount != ( walkwaySupport ? 6 : 3 ) ||
					   model.brushCount != ( walkwaySupport ? 2 : 0 ) || entities.Entity( index )->pairCount != 4 ) ) {
					common->Warning( "jkxQ3Convert: invalid Post hall collapse brush %d", index );
					return false;
				}
				if ( walkwayChunk ) {
					if ( flags != 1 || modelIndex != 411 || model.firstSurface != 14954 || model.surfaceCount != 10 ||
						 model.firstBrush != 6693 || model.brushCount != 4 ||
						 entities.Entity( index )->pairCount != 4 ) {
						common->Warning( "jkxQ3Convert: invalid Post hall2_chunk1 source model" );
						return false;
					}
					for ( int brushIndex = 0; brushIndex < model.brushCount; ++brushIndex ) {
						bspBrush_t	brush;
						bspShader_t shader;
						if ( !bsp.ReadBrush( model.firstBrush + brushIndex, brush ) ||
							 !bsp.ReadShader( brush.shader, shader ) ||
							 ( shader.contents & raven::CONTENTS_SOLID ) == 0 ) {
							common->Warning( "jkxQ3Convert: invalid Post hall2_chunk1 solid hull %d", brushIndex );
							return false;
						}
					}
				}
				float health = activationOnlyBreakable ? 0.0f : 10.0f;
				if ( entities.Find( index, "paintarget" ) != NULL ) {
					int		   shield;
					char	   shieldModel[ 32 ];
					int		   shieldModelIndex;
					bspModel_t shieldBounds;
					if ( !RunnerText( entities, index, "paintarget", runner.painTarget, sizeof( runner.painTarget ) ) ||
						 !sourceTargets.FindUnique( runner.painTarget, work, shield ) ||
						 !RunnerText( entities, shield, "model", shieldModel, sizeof( shieldModel ) ) ||
						 shieldModel[ 0 ] != '*' ||
						 !ModelIndex( shieldModel + 1, bsp.RecordCount( LUMP_MODELS ), shieldModelIndex ) ||
						 !bsp.ReadModel( shieldModelIndex, shieldBounds ) ||
						 !IsBrushlessForceField( bsp, shieldBounds ) ) {
						common->Warning( "jkxQ3Convert: deferred breakable %d (unsupported pain target)", index );
						continue;
					}
					runner.externalBrushClip = true;
				}
				if ( runner.delay != 0 || runner.wait != 0 || entities.Find( index, "model2" ) != NULL ||
					 entities.Find( index, "splashDamage" ) != NULL || entities.Find( index, "splashRadius" ) != NULL ||
					 entities.Find( index, "team" ) != NULL || !entities.Scalar( index, "health", health, found ) ||
					 health < ( activationOnlyBreakable ? 0.0f : 1.0f ) || health > 100000.0f ||
					 health != float( int( health ) ) ||
					 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ) {
					common->Warning( "jkxQ3Convert: deferred breakable entity %d (unsupported damage or target fields)",
									 index );
					continue;
				}
				runner.breakable	   = true;
				runner.breakableHeavy  = ( int( flags ) & 32 ) != 0;
				runner.breakableHealth = int( health );
				runner.breakableThin   = thinBreakable;
			}
			if ( door ) {
				runner.doorSpeed  = 400;
				runner.doorLip	  = 8;
				runner.doorDamage = 2;
				const entityString_t *team = entities.Find( index, "team" );
				const bool			  coolantDoor =
					( ( index == 286 && modelIndex == 108 ) || ( index == 287 && modelIndex == 109 ) ) &&
					team != NULL && entities.Equal( *team, "smalldoor" ) && flags == 0 && runner.wait == -1 &&
					idStr::Cmp( runner.targetName, "smalldoor" ) == 0 && entities.Entity( index )->pairCount == 7;
				const bool podDoor =
					( ( index == 308 && modelIndex == 121 ) || ( index == 309 && modelIndex == 122 ) ) &&
					team != NULL && entities.Equal( *team, "pod_door" ) && flags == 0 && runner.wait == 0 &&
					runner.targetName[ 0 ] == '\0' && entities.Entity( index )->pairCount == ( index == 308 ? 6 : 5 );
				if ( runner.delay != 0 || ( team != NULL && !coolantDoor && !podDoor ) ||
					 !RunnerText( entities, index, "target", runner.doorTargets[ 0 ],
								  sizeof( runner.doorTargets[ 0 ] ) ) ||
					 !RunnerText( entities, index, "opentarget", runner.doorTargets[ 1 ],
								  sizeof( runner.doorTargets[ 1 ] ) ) ||
					 !RunnerText( entities, index, "closetarget", runner.doorTargets[ 2 ],
								  sizeof( runner.doorTargets[ 2 ] ) ) ||
					 entities.Find( index, "target2" ) != NULL || entities.Find( index, "model2" ) != NULL ||
					 !entities.Scalar( index, "angle", runner.doorDirection, found ) ||
					 ( runner.doorDirection != -1 && runner.doorDirection != -2 &&
					   ( runner.doorDirection < 0 || runner.doorDirection > 360 ) ) ||
					 !entities.Scalar( index, "speed", runner.doorSpeed, found ) || runner.doorSpeed < 0 ||
					 !entities.Scalar( index, "lip", runner.doorLip, found ) ||
					 !entities.Scalar( index, "dmg", runner.doorDamage, found ) ) {
					common->Warning( "jkxQ3Convert: deferred door entity %d (unsupported mover fields)", index );
					continue;
				}
				if ( supplyDoor ) {
					const char *target = supplyIndex == 1 ? "goodie_use" : va( "goodie_use%d", supplyIndex );
					if ( modelIndex != 334 + supplyIndex * 3 || runner.doorDirection != -2 || runner.doorLip != 42 ||
						 runner.wait != -1 || runner.targetName[ 0 ] != '\0' ||
						 strcmp( runner.doorTargets[ 0 ], target ) != 0 || entities.Entity( index )->pairCount != 7 ) {
						common->Warning( "jkxQ3Convert: deferred Post supply door %d (source contract)", index );
						continue;
					}
					campaignSoundContext_t sounds = { assets, sceneStem, runners.sounds };
					if ( !CollectCampaignAudio( sounds, "sound/movers/goodie_fail.wav", ICARUS_SOUND_DEFAULT, false,
												runner.doorSupplySounds[ 0 ] ) ||
						 !CollectCampaignAudio( sounds, "sound/movers/goodie_pass.wav", ICARUS_SOUND_DEFAULT, false,
												runner.doorSupplySounds[ 1 ] ) ) {
						common->Warning( "jkxQ3Convert: missing Post supply door cues" );
						return false;
					}
					runner.doorSupplyKey = true;
				}
				if ( coolantDoor ) {
					if ( runner.doorDirection != ( index == 286 ? 360 : 180 ) ) {
						common->Warning( "jkxQ3Convert: deferred Base coolant door %d (unexpected direction)", index );
						continue;
					}
					idStr::Copynz( runner.doorTeam, "base_coolant_smalldoor", sizeof( runner.doorTeam ) );
					runner.doorTeamMember = index == 287;
					++coolantDoorCount;
				}
				if ( podDoor ) {
					const bool master = index == 308;
					if ( runner.doorDirection != ( master ? 270 : 90 ) ||
						 idStr::Cmp( runner.doorTargets[ 0 ], master ? "podenemies" : "" ) != 0 ) {
						common->Warning( "jkxQ3Convert: deferred Base pod door %d (unexpected direction or target)",
										 index );
						continue;
					}
					idStr::Copynz( runner.doorTeam, "base_pod_door", sizeof( runner.doorTeam ) );
					runner.doorTeamMember = !master;
					++podDoorCount;
				}
				runner.slidingDoor = true;
				runner.doorStartOpen	 = ( int( flags ) & doorStartOpen ) != 0;
				runner.externalBrushClip = runner.doorStartOpen;
				runner.doorLocked  = ( int( flags ) & doorLocked ) != 0;
				runner.doorCrusher = ( int( flags ) & doorCrusher ) != 0;
				runner.doorToggle  = ( int( flags ) & doorToggle ) != 0;
				if ( runner.wait == 0 ) {
					runner.wait = 2;
				}
				if ( runner.doorSpeed == 0 ) {
					runner.doorSpeed = 400;
				}
				if ( runner.doorDamage < 0 ) {
					runner.doorDamage = 0;
				}
			}
			if ( door || scriptedMover ) {
				char soundSet[ 128 ];
				if ( !RunnerText( entities, index, "soundset", soundSet, sizeof( soundSet ) ) ) {
					return false;
				}
				if ( soundSet[ 0 ] != '\0' ) {
					if ( !checkedDoorSounds ) {
						checkedDoorSounds = true;
						assetReference_t reference;
						if ( assets.Find( "sound/sound.txt", reference ) ) {
							idList<unsigned char> soundSetBytes;
							if ( !assets.Read( reference, soundSetBytes, MAX_DOOR_SOUND_FILE_BYTES ) ||
								 uint64_t( soundSetBytes.Num( ) ) > work ||
								 !doorSounds.Open( reinterpret_cast<const char *>( soundSetBytes.Ptr( ) ),
												   soundSetBytes.Num( ) ) ) {
								return false;
							}
							work -= uint64_t( soundSetBytes.Num( ) );
						}
					}
					const int			   firstSound	= runners.sounds.Num( );
					campaignSoundContext_t soundContext = { assets, sceneStem, runners.sounds };
					runner.doorSoundSet =
						CollectDoorSounds( doorSounds, soundSet, runner, soundContext, scriptedMover );
					if ( !runner.doorSoundSet ) {
						runners.sounds.SetNum( firstSound );
						memset( runner.doorSounds, 0, sizeof( runner.doorSounds ) );
						common->Warning( "jkxQ3Convert: unresolved mover sound set '%s' on entity %d", soundSet,
										 index );
					}
				}
			}
			if ( !usable || callback[ 0 ] == '\0' ) {
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			runner.usableCallback = true;
		}
		if ( hurtBrush && ( int( flags ) & hurtFalling ) != 0 ) {
			char	   modelName[ 32 ];
			int		   modelIndex;
			float	   damage;
			bspModel_t model;
			if ( ( int( flags ) & ~( hurtFalling | hurtNoProtection ) ) != 0 || runner.delay != 0 ||
				 !entities.Scalar( index, "dmg", damage, found ) || !found || damage != 10000 ||
				 !RunnerText( entities, index, "model", modelName, sizeof( modelName ) ) || modelName[ 0 ] != '*' ||
				 !ModelIndex( modelName + 1, bsp.RecordCount( LUMP_MODELS ), modelIndex ) || modelIndex == 0 ||
				 !bsp.ReadModel( modelIndex, model ) || model.surfaceCount != 0 || model.brushCount <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred falling-death trigger %d (unsupported source fields)", index );
				continue;
			}
			runner.triggerModel			  = modelIndex;
			runner.triggerHurtDamage	  = int( damage );
			campaignSoundContext_t sounds = { assets, sceneStem, runners.sounds };
			if ( !CollectCampaignAudio( sounds, "sound/chars/kyle/misc/falling1.mp3", ICARUS_SOUND_DEFAULT, false,
										runner.triggerSound ) ) {
				common->Warning( "jkxQ3Convert: missing Kyle falling scream on trigger %d", index );
			}
			runner.triggerFalling			  = true;
			runner.triggerFallingNoProtection = ( int( flags ) & hurtNoProtection ) != 0;
			runners.entries.Append( runner );
			++triggerCount;
			continue;
		}
		if ( walkwayHurt ) {
			const int  modelIndex = index == 19 ? 9 : 11;
			bspModel_t model;
			float	   damage;
			if ( flags != 9 || entities.Entity( index )->pairCount != 5 || runner.wait != 0 || runner.delay != 0 ||
				 !MatchPostDeathDonorField( entities, index, "model", index == 19 ? "*9" : "*11" ) ||
				 !entities.Scalar( index, "dmg", damage, found ) || !found || damage != 10000 ||
				 !bsp.ReadModel( modelIndex, model ) || model.surfaceCount != 0 || model.brushCount != 1 ||
				 model.firstBrush != ( index == 19 ? 6144 : 6146 ) ) {
				common->Warning( "jkxQ3Convert: invalid Post first walkway hurt volume %d", index );
				return false;
			}
			runner.triggerModel		 = modelIndex;
			runner.triggerHurtDamage = 10000;
			runner.walkwayHurt		 = true;
			runners.entries.Append( runner );
			++triggerCount;
			continue;
		}
		if ( coolantHurt || generatorHurt ) {
			char  modelName[ 32 ];
			float damage = 0.0f;
			const int	expectedDamage = coolantHurt ? 3 : ( index == 238 ? 20 : ( index == 648 ? 25 : 2 ) );
			const float expectedWait   = generatorHurt && index == 648 ? 0.5f : 1.0f;
			const int	expectedFlags  = generatorHurt ? 2 : 0; // Raven PLAYER_ONLY.
			if ( flags != expectedFlags || runner.delay != 0 || runner.wait != expectedWait || callback[ 0 ] != '\0' ||
				 runner.scriptTargetName[ 0 ] != '\0' || entities.Find( index, "origin" ) != NULL ||
				 entities.Find( index, "target" ) != NULL || entities.Find( index, "noise" ) != NULL ||
				 entities.Find( index, "NPC_targetname" ) != NULL || !entities.Scalar( index, "dmg", damage, found ) ||
				 !found || damage != expectedDamage ||
				 !RunnerText( entities, index, "model", modelName, sizeof( modelName ) ) || modelName[ 0 ] != '*' ) {
				common->Warning( "jkxQ3Convert: deferred campaign hazard %d (unsupported source fields)", index );
				continue;
			}
			char	  *end;
			const long modelIndex = strtol( modelName + 1, &end, 10 );
			bspModel_t model;
			if ( modelIndex <= 0 || modelIndex >= bsp.RecordCount( LUMP_MODELS ) || *end != '\0' ||
				 !bsp.ReadModel( int( modelIndex ), model ) || model.brushCount <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred campaign hazard %d (invalid brush model)", index );
				continue;
			}
			runner.triggerModel		  = int( modelIndex );
			runner.triggerHurtDamage	 = expectedDamage;
			runner.triggerHurtPlayerOnly = generatorHurt;
			runners.entries.Append( runner );
			++triggerCount;
			continue;
		}
		if ( trigger ) {
			const int  playerOnly	= 1;
			const int  facing		= 2;
			const int  useButton	= 4;
			const int  npcOnly		= 16;
			const int  inactive		= 128;
			const int  triggerFlags = int( flags );
			const bool playerTouch	= ( triggerFlags & playerOnly ) != 0;
			const bool npcTouch		= !playerTouch && ( triggerFlags & npcOnly ) != 0;
			const bool anyActorTouch = !playerTouch && !npcTouch;
			char modelName[ 32 ];
			char	   noise[ 512 ];
			if ( !RunnerText( entities, index, "model", modelName, sizeof( modelName ) ) || modelName[ 0 ] != '*' ||
				 ( triggerFlags & ~( playerOnly | facing | useButton | npcOnly | inactive ) ) != 0 ||
				 ( !playerTouch && ( triggerFlags & ( facing | useButton ) ) != 0 ) ||
				 !RunnerText( entities, index, "NPC_targetname", runner.triggerNPCName,
							  sizeof( runner.triggerNPCName ) ) ||
				 !RunnerText( entities, index, "target2", runner.triggerExitTarget,
							  sizeof( runner.triggerExitTarget ) ) ||
				 ( runner.triggerExitTarget[ 0 ] != '\0' &&
				   ( !playerTouch || triggerOnce || runner.delay != 0 || runner.wait < 0 ||
					 !entities.Scalar( index, "speed", runner.triggerExitDelay, found ) ||
					 runner.triggerExitDelay < 0 || runner.triggerExitDelay > 600 ) ) ||
				 !RunnerText( entities, index, "noise", noise, sizeof( noise ) ) ||
				 entities.Find( index, "soundSet" ) != NULL || entities.Find( index, "team" ) != NULL ||
				 runner.origin[ 0 ] != 0 || runner.origin[ 1 ] != 0 || runner.origin[ 2 ] != 0 ||
				 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
				 ( runner.relayTarget[ 0 ] == '\0' && callback[ 0 ] == '\0' && noise[ 0 ] == '\0' ) ||
				 !entities.Scalar( index, "random", runner.triggerRandom, found ) || runner.triggerRandom < 0 ||
				 ( runner.triggerRandom > 0 && runner.triggerRandom >= runner.wait ) ||
				 !entities.Scalar( index, "angle", runner.triggerYaw, found ) ||
				 ( ( int( flags ) & 2 ) != 0 && ( !found || runner.triggerYaw < 0 || runner.triggerYaw > 360 ) ) ) {
				common->Warning( "jkxQ3Convert: deferred brush trigger entity %d (unsupported source fields)", index );
				continue;
			}
			char	  *end;
			const long modelIndex = strtol( modelName + 1, &end, 10 );
			bspModel_t model;
			if ( modelIndex <= 0 || modelIndex >= bsp.RecordCount( LUMP_MODELS ) || *end != '\0' ||
				 !bsp.ReadModel( int( modelIndex ), model ) || model.brushCount <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred brush trigger entity %d (invalid brush model)", index );
				continue;
			}
			campaignSoundContext_t sounds = { assets, sceneStem, runners.sounds };
			if ( noise[ 0 ] != '\0' &&
				 !CollectCampaignSound( noise, 0, ICARUS_SOUND_ATTENUATED, runner.triggerSound, &sounds ) ) {
				common->Warning( "jkxQ3Convert: deferred brush trigger entity %d (unresolved sound)", index );
				continue;
			}
			runner.triggerModel	   = int( modelIndex );
			runner.triggerFacing   = ( triggerFlags & facing ) != 0;
			runner.triggerUse	   = ( triggerFlags & useButton ) != 0;
			runner.aimUseReplacesTouch = firstWalkwayPost && runner.triggerUse &&
										 strcmp( runner.targetName, "code_panels" ) == 0 &&
										 IsConsoleDigit( runner.relayTarget );
			runner.triggerNPCOnly  = npcTouch;
			runner.triggerAnyActor = anyActorTouch;
			runner.triggerCallback = callback[ 0 ] != '\0';
			if ( triggerOnce || runner.wait < 0 ) {
				runner.wait = -1;
			}
			if ( !runner.triggerCallback ) {
				runners.entries.Append( runner );
				++triggerCount;
				continue;
			}
		}
		if ( relay ) {
			if ( ( int( flags ) & ~128 ) != 0 || ( !counter && callback[ 0 ] != '\0' ) ||
				 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
				 ( runner.relayTarget[ 0 ] == '\0' && !checkpoint && ( !counter || callback[ 0 ] == '\0' ) ) ||
				 ( checkpoint && ( runner.targetName[ 0 ] == '\0' || flags != 0 || runner.delay != 0 ||
								   runner.wait != 0 || runner.relayTarget[ 0 ] != '\0' ) ) ||
				 ( delayedTarget &&
				   ( flags != 0 || count != 1 || runner.delay != 0 || runner.wait <= 0 ||
					 entities.Find( index, "random" ) != NULL || entities.Find( index, "target2" ) != NULL ) ) ) {
				common->Warning(
					"jkxQ3Convert: deferred relay entity %d (unsupported flags, callback or missing target)", index );
				++deferredRelays;
				continue;
			}
			if ( delayedTarget ) {
				runner.delay = runner.wait;
				runner.wait	 = 0;
			}
			runner.checkpoint		  = checkpoint;
			runner.changesActiveState = activate || deactivate;
			runner.activeState		  = activate;
			if ( counter ) {
				float resets = 0;
				if ( count < 0 || !entities.Scalar( index, "bounceCount", resets, found ) || resets != 0 ||
					 !RunnerText( entities, index, "target2", runner.counterTarget2,
								  sizeof( runner.counterTarget2 ) ) ) {
					common->Warning(
						"jkxQ3Convert: deferred counter entity %d (invalid count, reset or secondary target)", index );
					++deferredRelays;
					continue;
				}
				runner.counter = true;
				runner.count   = count == 0 ? 2 : int( count );
				runner.delay   = 0;
				runner.wait	   = -1;
			}
			if ( callback[ 0 ] == '\0' ) {
				runners.entries.Append( runner );
				++relayCount;
				continue;
			}
			runner.counterCallback = true;
		}
		idStr			 path;
		assetReference_t reference;
		int				&deferredCallback = counter ? deferredRelays : deferred;
		const bool		 difficultyRunner = classname != NULL && entities.Equal( *classname, "target_scriptrunner" );
		const int		 difficultyShift  = 8;
		const int		 difficultyMask	  = 7 << difficultyShift;
		const int		 allowedFlags	  = 1 | 128 | ( difficultyRunner ? difficultyMask : 0 );
		if ( ( !trigger && ( int( flags ) & ~allowedFlags ) != 0 ) || !CanonicalIcarusPath( callback, path ) ||
			 !assets.Find( path, reference ) || !assets.Read( reference, bytes, 1024u * 1024u ) ) {
			common->Warning( "jkxQ3Convert: deferred runner entity %d (unsupported flags or unavailable callback '%s')",
							 index, callback );
			++deferredCallback;
			continue;
		}
		if ( difficultyRunner ) {
			runner.excludedSkills = ( int( flags ) & difficultyMask ) >> difficultyShift;
		}
		const firstWalkwayCallback_t *walkway = firstWalkwayPost ? FirstWalkwayCallback( index ) : NULL;
		if ( walkway != NULL &&
			 ( !difficultyRunner || entities.Entity( index )->pairCount != 4 || flags != 0 || count != 1 ||
			   runner.wait != 0 || runner.delay != 0 || runner.scriptTargetName[ 0 ] != '\0' ||
			   strcmp( runner.targetName, walkway->alias ) != 0 || path.Icmp( walkway->path ) != 0 ||
			   !hasRunnerOrigin || !FirstWalkwayCallbackIdentity( *walkway, bytes ) ) ) {
			common->Warning( "jkxQ3Convert: first walkway invalid source runner or callback hash %d '%s'", index,
							 path.c_str( ) );
			return false;
		}
		const bool checkBigDoor	 = path.Icmp( "scripts/kejim_post/check_bigdoor.ibi" ) == 0;
		const bool finishBigDoor = path.Icmp( "scripts/kejim_post/finish_checking_door.ibi" ) == 0;
		if ( checkBigDoor || finishBigDoor ) {
			const char *alias = checkBigDoor ? "run_check_door" : "finish_check";
			if ( !difficultyRunner || index != ( checkBigDoor ? 338 : 11 ) ||
				 entities.Entity( index )->pairCount != 4 || flags != 0 || count != 1 || runner.wait != 0 ||
				 runner.delay != 0 || strcmp( runner.targetName, alias ) != 0 || runner.scriptTargetName[ 0 ] != '\0' ||
				 !hasRunnerOrigin ) {
				common->Warning( "jkxQ3Convert: invalid Post door check runner %d (source contract)", index );
				return false;
			}
		}
		if ( path.Icmp( "scripts/kejim_base/dangerset.ibi" ) == 0 ) {
			const int preset = index == 1361 ? 1 : ( index == 1452 ? 2 : ( index == 1454 ? 3 : 0 ) );
			float	  value	 = 0.0f;
			if ( preset == 0 || classname == NULL || !entities.Equal( *classname, "target_scriptrunner" ) ||
				 idStr::Icmp( runner.targetName, va( "scenario%d", preset ) ) != 0 ||
				 !entities.Scalar( index, "parm1", value, found ) || !found || value != float( preset ) ) {
				common->Warning( "jkxQ3Convert: invalid Base danger scenario %d", index );
				return false;
			}
			runner.numericParmCount	 = 1;
			runner.numericParms[ 0 ] = preset;
		}
		const bool cinematic2 = index == 115 && path.Icmp( "scripts/cinematics/cinematic2.ibi" ) == 0;
		const bool cinematic3 = index == 1470 && path.Icmp( "scripts/cinematics/cinematic3.ibi" ) == 0;
		if ( cinematic3 && !HaveCinematic3Actors( ) ) {
			common->Warning( "jkxQ3Convert: deferred runner %d (missing native cinematic3 actor bundle)", index );
			++deferredCallback;
			continue;
		}
		if ( ( cinematic2 && !HaveCinematicHandProp( CINEMATIC_COMLINK_MODEL ) ) ||
			 ( cinematic3 && !HaveCinematicHandProp( CINEMATIC_CRYSTAL_MODEL ) ) ) {
			common->Warning( "jkxQ3Convert: deferred runner %d (missing native cinematic hand prop bundle)", index );
			++deferredCallback;
			continue;
		}
		const uint64_t scriptWork = uint64_t( bytes.Num( ) ) * 3 + assets.Diagnostic( ).references;
		if ( scriptWork > work ) {
			return false;
		}
		work -= scriptWork;
		icarusView_t script;
		if ( !script.Open( bytes.Ptr( ), bytes.Num( ) ) || script.Count( ) > 2048 ) {
			common->Warning( "jkxQ3Convert: deferred runner entity %d (invalid or oversized callback '%s')", index,
							 path.c_str( ) );
			++deferredCallback;
			continue;
		}
		translated.Clear( false );
		char stem[ 32 ];
		const bool coolantCycle	   = index == 1563 && path.Icmp( "scripts/kejim_base/coolant_cycle.ibi" ) == 0;
		const bool coolantShutdown = index == 557 && path.Icmp( "scripts/kejim_base/coolant.ibi" ) == 0;
		const bool mouseZaps =
			path.Icmp( "scripts/kejim_base/mousezaps.ibi" ) == 0 && idStr::Icmp( runner.targetName, "startzaps" ) == 0;
		idList<const char *> absentZapTargets;
		if ( mouseZaps && ( flags != 0 || count != 1 || runner.delay != 0 || runner.wait != 0 ||
							!ReadBaseMouseZapTargets( entities, work, absentZapTargets ) ) ) {
			common->Warning( "jkxQ3Convert: invalid Base mouse-zap runner or receivers" );
			return false;
		}
		if ( coolantCycle && ( !difficultyRunner || flags != 0 || count != 1 || runner.delay != 0 || runner.wait != 0 ||
							   idStr::Icmp( runner.targetName, "coolant_enemies" ) != 0 ) ) {
			common->Warning( "jkxQ3Convert: invalid Base coolant cycle runner" );
			return false;
		}
		idStr::snPrintf( stem, sizeof( stem ), coolantShutdown ? "runner_%d_source" : "runner_%d", index );
		icarusTranslation_t result;
		const int			   firstSound	= runners.sounds.Num( );
		campaignSoundContext_t soundContext = { assets, sceneStem, runners.sounds };
		bool				   translatedCallback =
			coolantCycle || mouseZaps
				? WriteIcarusTimedUseCycle( script, index, &translated, result, mouseZaps ? &absentZapTargets : NULL )
				: WriteIcarusScript( script, stem, &translated, result, CollectCampaignSound, &soundContext );
		if ( mouseZaps && !translatedCallback ) {
			common->Warning( "jkxQ3Convert: invalid Base mouse-zap callback (opcode %u at byte %d)", result.opcode,
							 result.offset );
			return false;
		}
		char failurePath[ 512 ] = { };
		if ( !translatedCallback && result.opcode == ravenIcarus::ID_RUN ) {
			runners.sounds.SetNum( firstSound );
			translated.Clear( false );
			campaignRunContext_t runContext = { assets, work };
			translatedCallback =
				WriteIcarusScriptWithRuns( script, path.c_str( ), stem, &translated, result, failurePath, work,
										   LoadCampaignIcarusRun, &runContext, CollectCampaignSound, &soundContext );
		}
		if ( !translatedCallback ) {
			runners.sounds.SetNum( firstSound );
			common->Warning( "jkxQ3Convert: deferred runner entity %d callback '%s' (opcode %u at byte %d)", index,
							 failurePath[ 0 ] != '\0' ? failurePath : path.c_str( ), result.opcode, result.offset );
			++deferredCallback;
			continue;
		}
		if ( path.Icmp( "scripts/kejim_post/jan_control_booth1.ibi" ) == 0 ||
			 path.Icmp( "scripts/kejim_post/jan_open_doors.ibi" ) == 0 ) {
			idList<unsigned char> busyBytes;
			idFile_Memory		  busyScript;
			if ( !BindEncounterActorScript( assets, "scripts/kejim_post/jan_busy.ibi", "post_jan_busy", boundJanBusy,
											busyBytes, busyScript, work, runners, &soundContext ) ) {
				return false;
			}
		}
		if ( path.Icmp( "scripts/kejim_post/need_jan.ibi" ) == 0 ) {
			// The previous console scene suppresses combat until this rescue handoff.
			idStr scriptText;
			scriptText.Append( translated.GetDataPtr( ), translated.Length( ) );
			const char releasePose[] = "\tif ( !owner.jkxSetActor( \"SET_ANIM_HOLDTIME_BOTH\", 0 ) ) { return; }\n";
			if ( scriptText.Find( releasePose ) < 0 ) {
				return false;
			}
			scriptText.Replace( releasePose,
								"\tif ( !owner.jkxSetActor( \"SET_ANIM_HOLDTIME_BOTH\", 0 ) ) { return; }\n"
								"\tif ( !owner.jkxSetActor( \"SET_IGNOREENEMIES\", 0 ) ) { return; }\n" );
			translated.Clear( false );
			translated.Write( scriptText.c_str( ), scriptText.Length( ) );
		}
		if ( path.Icmp( "scripts/kejim_post/rotate_dish.ibi" ) == 0 ) {
			// Keep camera ownership in the switch thread, including when a mover command fails.
			idStr scriptText;
			scriptText.Append( translated.GetDataPtr( ), translated.Length( ) );
			const char camera[] = "if ( !sys.jkxCameraBegin( \"radar_cam\", 90.000 ) ) { return; }";
			const char dispatch[] =
				"owner.jkxAffect( \"radar_dish\", \"icarus_runner_256_affect_798\", \"runner_256:798\" );";
			if ( scriptText.Find( camera ) < 0 || scriptText.Find( dispatch ) < 0 ) {
				return false;
			}
			scriptText.Replace( "\tsys.firstPerson();\n", "" );
			scriptText.Replace( camera, "entity dish = sys.getEntity( \"q3_mover_352\" );\n"
										"\tif ( !dish || !sys.jkxCameraBegin( \"radar_cam\", 90.000 ) ) { return; }" );
			scriptText.Replace( dispatch, "icarus_runner_256_affect_798( dish );\n\tsys.firstPerson();" );
			translated.Clear( false );
			if ( translated.Write( scriptText.c_str( ), scriptText.Length( ) ) != scriptText.Length( ) ) {
				return false;
			}
			// Retail's target string has no receiver. The trigger's use script owns this action.
			runner.relayTarget[ 0 ] = '\0';
		}
		if ( coolantShutdown ) {
			static const char shutdownWrapper[] =
				"void icarus_runner_557( entity owner ) {\n"
				"\tif ( $q3_runner_1563 ) { $q3_runner_1563.setKey( \"inactive\", \"1\" ); }\n"
				"\ticarus_runner_557_source( owner );\n"
				"}\n";
			if ( translated.Write( shutdownWrapper, sizeof( shutdownWrapper ) - 1 ) != sizeof( shutdownWrapper ) - 1 ) {
				return false;
			}
		}
		mapScriptRunner_t skip = { };
		idFile_Memory	  skipTranslated;
		if ( cinematic2 || cinematic3 ) {
			const char			 *source = cinematic2 ? "cinematics/cinematic2_skip" : "cinematics/cinematic3_skip";
			idStr				  skipPath;
			icarusInstruction_t	  registration;
			icarusMember_t		  field;
			icarusMember_t		  callbackPath;
			assetReference_t	  skipReference;
			idList<unsigned char> skipBytes;
			icarusView_t		  skipScript;
			icarusTranslation_t	  skipResult = { };
			char				  skipStem[ 32 ];
			idStr::snPrintf( skipStem, sizeof( skipStem ), "skip_runner_%d", index );
			if ( !script.ReadInstruction( icarusView_t::FIRST_INSTRUCTION, registration ) ||
				 registration.opcode != ravenIcarus::ID_SET || registration.flags != 0 ||
				 registration.memberCount != 2 || !script.ReadMember( registration, 0, field ) ||
				 field.Text( ) == NULL || idStr::Icmp( field.Text( ), "SET_CINEMATIC_SKIPSCRIPT" ) != 0 ||
				 !script.ReadMember( registration, 1, callbackPath ) || callbackPath.Text( ) == NULL ||
				 idStr::Icmp( callbackPath.Text( ), source ) != 0 || !CanonicalIcarusPath( source, skipPath ) ||
				 !assets.Find( skipPath, skipReference ) || !assets.Read( skipReference, skipBytes, 16384 ) ||
				 !skipScript.Open( skipBytes.Ptr( ), skipBytes.Num( ) ) || skipScript.Count( ) > 64 ||
				 !WriteIcarusScript( skipScript, skipStem, &skipTranslated, skipResult, CollectCampaignSound,
									 &soundContext ) ) {
				runners.sounds.SetNum( firstSound );
				common->Warning( "jkxQ3Convert: deferred runner %d: skip '%s' unavailable (opcode %u at byte %d)",
								 index, source, skipResult.opcode, skipResult.offset );
				++deferredCallback;
				continue;
			}
			const uint64_t skipWork = uint64_t( skipBytes.Num( ) ) * 3 + assets.Diagnostic( ).references;
			if ( skipWork > work || runners.entries.Num( ) - combatPointCount >= RUNNER_LIMIT - 2 ) {
				return false;
			}
			work -= skipWork;
			skip.sourceEntity  = index;
			skip.cinematicSkip = true;
			idStr::Copynz( skip.sourceScript, skipPath.c_str( ), sizeof( skip.sourceScript ) );
		}
		idFile_Memory crystalUp;
		if ( path.Icmp( "scripts/kejim_base/crystals_down.ibi" ) == 0 ) {
			const char			 *alternate = "scripts/kejim_base/crystals_up.ibi";
			assetReference_t	  upReference;
			idList<unsigned char> upBytes;
			icarusView_t		  upScript;
			icarusTranslation_t	  upResult = { };
			if ( index != 80 || count != -1 || flags != 0 || runner.delay != 0 || runner.wait != 0 ||
				 idStr::Icmp( runner.targetName, "crystal_pains" ) != 0 || !assets.Find( alternate, upReference ) ||
				 !assets.Read( upReference, upBytes, 16384 ) || !upScript.Open( upBytes.Ptr( ), upBytes.Num( ) ) ||
				 upScript.Count( ) > 64 ||
				 !WriteIcarusScript( upScript, "base_crystals_up", &crystalUp, upResult, CollectCampaignSound,
									 &soundContext ) ) {
				common->Warning( "jkxQ3Convert: deferred runner %d: alternate '%s' unavailable (opcode %u at byte %d)",
								 index, alternate, upResult.opcode, upResult.offset );
				runners.sounds.SetNum( firstSound );
				++deferredCallback;
				continue;
			}
			const uint64_t upWork = uint64_t( upBytes.Num( ) ) * 3 + assets.Diagnostic( ).references;
			if ( upWork > work ) {
				return false;
			}
			work -= upWork;
			runner.crystalCallback = true;
		}
		if ( checkBigDoor ) {
			// The retail callback re-enables combat after Kyle's wait_here cue.
			// Restore perception without the SDK's unseen proximity acquisition.
			const char callback[] = "void icarus_runner_338_affect_1529( entity owner ) {\n";
			const char hold[] = "\tif ( !owner.jkxSetActor( \"SET_HOLD_DISABLE_ENEMY_PROXIMITY\", 1 ) ) { return; }\n";
			idStr	   scriptText;
			scriptText.Append( translated.GetDataPtr( ), translated.Length( ) );
			const int entry = scriptText.Find( callback );
			if ( entry < 0 || scriptText.Find( callback, true, entry + sizeof( callback ) - 1 ) >= 0 ) {
				common->Warning( "jkxQ3Convert: Post door wait callback changed" );
				return false;
			}
			scriptText.Insert( hold, entry + sizeof( callback ) - 1 );
			translated.Clear( false );
			if ( translated.Write( scriptText.c_str( ), scriptText.Length( ) ) != scriptText.Length( ) ) {
				return false;
			}
		}
		const int length = translated.Length( );
		const int skipLength = skipTranslated.Length( );
		const int crystalLength = crystalUp.Length( );
		if ( length + skipLength + crystalLength > RUNNER_SCRIPT_LIMIT - runners.script.Length( ) ||
			 ( crystalLength > 0 && runners.script.Write( crystalUp.GetDataPtr( ), crystalLength ) != crystalLength ) ||
			 runners.script.Write( translated.GetDataPtr( ), length ) != length ||
			 ( skipLength > 0 && runners.script.Write( skipTranslated.GetDataPtr( ), skipLength ) != skipLength ) ) {
			return false;
		}
		if ( skip.cinematicSkip ) {
			runners.entries.Append( skip );
		}
		if ( counter ) {
			++relayCount;
		} else if ( trigger ) {
			++triggerCount;
		} else if ( runner.usableCallback ) {
			++usableCount;
		} else {
			runner.count = int( count );
		}
		runner.runOnActivator = ( int( flags ) & 1 ) != 0;
		idStr::Copynz( runner.sourceScript, path.c_str( ), sizeof( runner.sourceScript ) );
		runners.entries.Append( runner );
		if ( cinematic3 ) {
			const int			  boundarySource = 232;
			const entityString_t *className		 = entities.Find( boundarySource, "classname" );
			const entityString_t *target		 = entities.Find( boundarySource, "targetname" );
			const entityString_t *destination	 = entities.Find( boundarySource, "mapname" );
			mapScriptRunner_t	  boundary		 = { };
			if ( className == NULL || !entities.Equal( *className, "target_level_change" ) || target == NULL ||
				 !entities.Equal( *target, "endlevel" ) || destination == NULL ||
				 !entities.Equal( *destination, "artus_mine" ) ||
				 !entities.Vector( boundarySource, "origin", boundary.origin, found ) || !found ||
				 runners.entries.Num( ) - combatPointCount >= RUNNER_LIMIT ) {
				common->Warning( "jkxQ3Convert: rejected authored Kejim Base exit 232" );
				return false;
			}
			boundary.sourceEntity	  = boundarySource;
			boundary.campaignBoundary = true;
			idStr::Copynz( boundary.targetName, "endlevel", sizeof( boundary.targetName ) );
			idStr::Copynz( boundary.nextMap, "artus_mine", sizeof( boundary.nextMap ) );
			runners.entries.Append( boundary );
			++relayCount;
		}
	}
	if ( firstWalkwayPost ) {
		if ( CheckFirstWalkwayClosure( entities, runners ) ) {
			common->Printf( "jkxQ3Convert: verified first walkway callbacks and native receivers\n" );
			common->Printf( "jkxQ3Convert: preserved #315 byte 524 broken_pipe_fx as the authored unmatched USE\n" );
		} else if ( baseExitStem != NULL ) {
			common->Warning( "jkxQ3Convert: incomplete first walkway; refusing to publish linked Kejim Post" );
			return false;
		} else {
			// Standalone diagnostic exports must never present a dead progression trigger.
			for ( int i = runners.entries.Num( ) - 1; i >= 0; --i ) {
				const int sourceEntity = runners.entries[ i ].sourceEntity;
				if ( sourceEntity == 18 || sourceEntity == 316 ) {
					runners.entries.RemoveIndex( i );
					--triggerCount;
				} else if ( FirstWalkwayCallback( sourceEntity ) != NULL ) {
					runners.entries.RemoveIndex( i );
					++deferred;
				}
			}
			common->Warning( "jkxQ3Convert: standalone Post omits incomplete first walkway activation" );
		}
	}
	int	 crystalPods	 = 0;
	bool crystalSequence = false;
	for ( int entry = 0; entry < runners.entries.Num( ); ++entry ) {
		crystalPods += runners.entries[ entry ].crystalPod ? 1 : 0;
		crystalSequence |= runners.entries[ entry ].crystalCallback;
	}
	if ( ( crystalSequence || crystalPods != 0 ) && ( !crystalSequence || crystalPods != 14 ) ) {
		common->Warning( "jkxQ3Convert: incomplete Base crystal sequence: %d of 14 pods, callback %d", crystalPods,
						 crystalSequence );
		return false;
	}
	if ( coolantDoorCount != 0 && coolantDoorCount != 2 ) {
		common->Warning( "jkxQ3Convert: Base coolant door exported %d of 2 source halves", coolantDoorCount );
		return false;
	}
	if ( coolantDoorCount == 2 ) {
		common->Printf( "jkxQ3Convert: prepared native JK2 Base coolant door pair\n" );
	}
	if ( podDoorCount != 0 && podDoorCount != 2 ) {
		common->Warning( "jkxQ3Convert: Base pod door exported %d of 2 source halves", podDoorCount );
		return false;
	}
	if ( coolantGuardCount != 0 && coolantGuardCount != 4 ) {
		common->Warning( "jkxQ3Convert: Base coolant encounter exported %d of 4 source guards", coolantGuardCount );
		return false;
	}
	if ( cutterGuardCount != 0 && cutterGuardCount != 7 ) {
		common->Warning( "jkxQ3Convert: Base cutter encounter exported %d of 7 source guards", cutterGuardCount );
		return false;
	}
	if ( podGuardCount != 0 && podGuardCount != 4 ) {
		common->Warning( "jkxQ3Convert: Base pod encounter exported %d of 4 unscripted guards", podGuardCount );
		return false;
	}
	if ( turretRunnerCount != 0 && turretRunnerCount != 2 ) {
		common->Warning( "jkxQ3Convert: Base turret encounter exported %d of 2 scripted guards", turretRunnerCount );
		return false;
	}
	if ( fieldRunnerCount != 0 && fieldRunnerCount != 2 ) {
		common->Warning( "jkxQ3Convert: Base field encounter exported %d of 2 source runners", fieldRunnerCount );
		return false;
	}
	if ( crystalGuardCount != 0 && crystalGuardCount != 8 ) {
		common->Warning( "jkxQ3Convert: Base crystal encounter exported %d of 8 source guards", crystalGuardCount );
		return false;
	}
	if ( crystalGuardCount == 8 ) {
		common->Printf( "jkxQ3Convert: prepared 8 native JK2 Base crystal combat spawners\n" );
	}
	if ( dangerBlockCount != 0 && dangerBlockCount != 90 ) {
		common->Warning( "jkxQ3Convert: Base danger room exported %d of 90 source movers", dangerBlockCount );
		return false;
	}
	if ( dangerBlockCount != 0 ) {
		common->Printf( "jkxQ3Convert: prepared %d native JK2 danger-room movers\n", dangerBlockCount );
	}
	if ( kejimTurretMap && !firstWalkwayPost && !ValidateBaseExaminerBindings( runners, work ) ) {
		return false;
	}
	if ( baseExitStem != NULL ) {
		bool haveExitTrigger = false;
		for ( int i = 0; i < runners.entries.Num( ); ++i ) {
			const mapScriptRunner_t &entry = runners.entries[ i ];
			if ( entry.sourceEntity == 279 && entry.triggerModel == 118 && entry.wait == -1 ) {
				haveExitTrigger = true;
				break;
			}
		}
		idStr nextMap;
		if ( !IsKejimPostExit( entities ) || !haveExitTrigger ||
			 runners.entries.Num( ) - combatPointCount >= RUNNER_LIMIT ||
			 !ResolveKejimBaseDestination( assets, baseExitStem, settings.limits, work, nextMap,
										   runners.playerDefinition ) ) {
			common->Warning( "jkxQ3Convert: rejected the authored Post exit or unverified converted Base destination" );
			return false;
		}
		mapScriptRunner_t transition = { };
		transition.sourceEntity		 = 278;
		bool found;
		if ( !entities.Vector( 278, "origin", transition.origin, found ) || !found ) {
			return false;
		}
		idStr::Copynz( transition.targetName, "to_kejim_base", sizeof( transition.targetName ) );
		idStr::Copynz( transition.nextMap, nextMap.c_str( ), sizeof( transition.nextMap ) );
		runners.entries.Append( transition );
		++relayCount;
		common->Printf( "jkxQ3Convert: bound authored Post exit 278/279 to %s\n", nextMap.c_str( ) );
	}
	const char *const baseSpawnPaths[] = { "scripts/kejim_base/ambush_crouch2.ibi",
										   "scripts/kejim_base/ambush_stand.ibi", "scripts/common/crouchshoot.ibi",
										   "scripts/kejim_base/ignore_attack.ibi",
										   "scripts/kejim_base/ambush_crouch.ibi" };
	const char *const baseSpawnStems[] = { "base_ambush_crouch2", "base_ambush_stand", "base_key2_spawn",
										   "base_key3_spawn", "base_lab_miner_crouch" };
	const int		  baseSpawnInstructionCounts[] = { 5, 5, 6, 6, 5 };
	const int		  baseSpawnCount			   = int( sizeof( baseSpawnPaths ) / sizeof( baseSpawnPaths[ 0 ] ) );
	bool			  boundBaseSpawn[ sizeof( baseSpawnPaths ) / sizeof( baseSpawnPaths[ 0 ] ) ] = { };
	for ( int i = 0; i < runners.entries.Num( ); ++i ) {
		mapScriptRunner_t &entry = runners.entries[ i ];
		const bool		   labMiner = idStr::Icmp( entry.actorSpawnDef, "base_lab_miner" ) == 0;
		if ( !labMiner && entry.actorKind != MAP_ACTOR_BASE_AMBUSH_GUARD &&
			 entry.actorKind != MAP_ACTOR_BASE_SECURITY_OFFICER ) {
			continue;
		}
		int callbackIndex = 0;
		while ( callbackIndex < baseSpawnCount &&
				idStr::Icmp( entry.sourceScript, baseSpawnPaths[ callbackIndex ] ) != 0 ) {
			++callbackIndex;
		}
		if ( callbackIndex == baseSpawnCount ) {
			if ( labMiner ) {
				return false;
			}
			continue;
		}
		if ( ( callbackIndex == 1 || labMiner ) && !haveBaseTripMine ) {
			common->Warning( "jkxQ3Convert: deferred Base actor %d spawn callback '%s' (trip1 mine not exported)",
							 entry.sourceEntity, entry.sourceScript );
			if ( labMiner ) {
				return false;
			}
			continue;
		}
		const char *role =
			labMiner ? "lab miner"
					 : ( entry.actorKind == MAP_ACTOR_BASE_SECURITY_OFFICER ? "security officer" : "ambush guard" );
		if ( !boundBaseSpawn[ callbackIndex ] ) {
			assetReference_t	reference;
			icarusView_t		view;
			icarusTranslation_t result = { };
			translated.Clear( false );
			if ( !assets.Find( entry.sourceScript, reference ) || !assets.Read( reference, bytes, 1024u ) ||
				 !view.Open( bytes.Ptr( ), bytes.Num( ) ) ||
				 view.Count( ) != baseSpawnInstructionCounts[ callbackIndex ] ||
				 !WriteIcarusScript( view, baseSpawnStems[ callbackIndex ], &translated, result ) ) {
				common->Warning( "jkxQ3Convert: deferred Base actor %d spawn callback '%s' (opcode %u at byte %d)",
								 entry.sourceEntity, entry.sourceScript, result.opcode, result.offset );
				if ( labMiner ) {
					return false;
				}
				continue;
			}
			const uint64_t scriptWork = uint64_t( bytes.Num( ) ) * 3;
			const int	   length	  = translated.Length( );
			if ( scriptWork > work || length > RUNNER_SCRIPT_LIMIT - runners.script.Length( ) ||
				 runners.script.Write( translated.GetDataPtr( ), length ) != length ) {
				return false;
			}
			work -= scriptWork;
			boundBaseSpawn[ callbackIndex ] = true;
		}
		entry.actorSpawnCallback = true;
		if ( labMiner ) {
			idStr::snPrintf( entry.actorSpawnFunction, sizeof( entry.actorSpawnFunction ), "icarus_%s",
							 baseSpawnStems[ callbackIndex ] );
		}
		if ( entry.securityKey == 2 ) {
			// The authored callback now owns the initial crouch at activation.
			entry.actorInitialCrouch = false;
		}
		common->Printf( "jkxQ3Convert: bound Base %s %d spawn callback '%s'\n", role, entry.sourceEntity,
						entry.sourceScript );
	}
	if ( shuttleGuardCount != 0 ) {
		const char *guardScript		= "scripts/kejim_post/attack_kyle2.ibi";
		bool		haveAngerRunner = false;
		for ( int i = 0; i < runners.entries.Num( ); ++i ) {
			const mapScriptRunner_t &entry = runners.entries[ i ];
			if ( idStr::Icmp( entry.targetName, "run_anger_shuttle" ) == 0 &&
				 idStr::Icmp( entry.sourceScript, "scripts/kejim_post/anger_shuttle.ibi" ) == 0 && entry.count == 1 ) {
				haveAngerRunner = true;
				break;
			}
		}
		assetReference_t	reference;
		icarusView_t		view;
		icarusInstruction_t remove;
		icarusInstruction_t use;
		icarusMember_t		removedTarget;
		icarusMember_t		usedTarget;
		icarusTranslation_t result;
		translated.Clear( false );
		if ( haveAngerRunner && assets.Find( guardScript, reference ) && assets.Read( reference, bytes, 1024u ) &&
			 view.Open( bytes.Ptr( ), bytes.Num( ) ) && view.Count( ) == 2 &&
			 view.ReadInstruction( icarusView_t::FIRST_INSTRUCTION, remove ) &&
			 remove.opcode == ravenIcarus::ID_REMOVE && view.ReadMember( remove, 0, removedTarget ) &&
			 removedTarget.Text( ) != NULL && idStr::Icmp( removedTarget.Text( ), "run_start_level" ) == 0 &&
			 view.ReadInstruction( remove.nextOffset, use ) && use.opcode == ravenIcarus::ID_USE &&
			 view.ReadMember( use, 0, usedTarget ) && usedTarget.Text( ) != NULL &&
			 idStr::Icmp( usedTarget.Text( ), "run_anger_shuttle" ) == 0 &&
			 WriteIcarusScript( view, "shuttle_guard_callback", &translated, result ) ) {
			const uint64_t scriptWork = uint64_t( bytes.Num( ) ) * 3;
			const int	   length	  = translated.Length( );
			if ( scriptWork > work || length > RUNNER_SCRIPT_LIMIT - runners.script.Length( ) ||
				 runners.script.Write( translated.GetDataPtr( ), length ) != length ) {
				return false;
			}
			work -= scriptWork;
			for ( int i = 0; i < runners.entries.Num( ); ++i ) {
				mapScriptRunner_t &entry = runners.entries[ i ];
				if ( entry.actorKind == MAP_ACTOR_STORMTROOPER ) {
					idStr::Copynz( entry.sourceScript, guardScript, sizeof( entry.sourceScript ) );
				}
			}
		} else {
			common->Warning(
				"jkxQ3Convert: shuttle guard anger/death callbacks deferred (incomplete anger_shuttle closure)" );
		}
	}
	common->Printf( "jkxQ3Convert: prepared %d native JK2 script runners, %d deferred\n",
					runners.entries.Num( ) - relayCount - triggerCount - usableCount - navGoalCount - combatPointCount -
						janCount - cinematicActorCount - cockpitSpeakerCount - cinematicAudioCount - shuttleGuardCount -
						baseAmbushGuardCount - sentryCount - crystalGuardCount - fieldRunnerCount - turretRunnerCount -
						podGuardCount - coolantGuardCount - cutterGuardCount - baseSecurityCount - fixedBeamCount -
						mouseSpawnerCount - beamTrainCount - movingBeamCount - coolantSteamCount - hallSteamCount -
						tubeEffectCount - elevatorGuardCount - shieldPickupCount - bactaPickupCount -
						floorStationCount - securityCount - loosePickupCount,
					deferred );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 point relays, %d deferred\n", relayCount, deferredRelays );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 brush triggers\n", triggerCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 navigation goals\n", navGoalCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 combat points\n", combatPointCount );
	common->Printf( "jkxQ3Convert: prepared %d native Jan actors\n", janCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 cockpit actors\n", cinematicActorCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 shuttle guards\n", shuttleGuardCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 Base ambush guards\n", baseAmbushGuardCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 Base security entities\n", baseSecurityCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 cockpit speakers\n", cockpitSpeakerCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 Kejim audio targets\n", cinematicAudioCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 Base mouse spawners\n", mouseSpawnerCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 moving beam trains\n", beamTrainCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 moving beams\n", movingBeamCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 fixed beams\n", fixedBeamCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 bacta pickups\n", bactaPickupCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 floor stations\n", floorStationCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 security cameras\n", securityCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 shield pickups\n", shieldPickupCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 loose battery and blaster ammo pickups\n", loosePickupCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 Base elevator guards\n", elevatorGuardCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 Base tube effects\n", tubeEffectCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 coolant steam emitters\n", coolantSteamCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 hall steam emitters\n", hallSteamCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 toggled brush entities\n", usableCount );
	return true;
}

static bool ExportMap( const bspView_t &bsp, const unsigned char *sourceBytes, int modelIndex, const char *stem,
					   bool withModel, const char *const *materials = NULL, int materialCount = 0,
					   uint64_t extraHeld = 0, uint64_t remainingWork = 64u * 1024u * 1024u,
					   uint64_t remainingOutput = 512u * 1024u * 1024u, const mapFog_t *fogs = NULL, int fogCount = 0,
					   const sunLight_t *suns = NULL, int sunCount = 0, const lightRaySettings_t *pointTrim = NULL,
					   const lightRaySettings_t *spotTrim = NULL, const mapSurfaceLight_t *surfaceLights = NULL,
					   int surfaceLightCount = 0, bool groupPoints = false, campaignRunners_t *campaign = NULL,
					   const procAreaView_t *projectorAreas = NULL, uint32_t projectorMapCRC = 0,
					   bool inlineWorld = false, bool bakeOnlyPoints = false,
					   const worldTriangleTrace_t *worldTriangles = NULL, bool skipProvisionalRamps = false ) {
	entitySettings_t entitySettings;
	entitySettings.limits.maximumReferences = remainingWork;
	if ( extraHeld >= entitySettings.limits.memoryLimit ) {
		common->Warning( "jkxQ3Convert: scene dependencies exhaust working memory" );
		return false;
	}
	entitySettings.limits.memoryLimit -= size_t( extraHeld );
	entityView_t entities;
	if ( !entities.Open( bsp, entitySettings ) ) {
		common->Warning( "jkxQ3Convert: source entity decode failed (%d, entity %d, byte %d)",
						 int( entities.Diagnostic( ).error ), entities.Diagnostic( ).entity,
						 entities.Diagnostic( ).offset );
		return false;
	}
	mapSettings_t	   settings;
	idList<mapStart_t> starts;
	settings.geometry.limits.memoryLimit -= size_t( extraHeld );
	settings.geometry.limits.maximumReferences = remainingWork;
	if ( !PrepareStarts( bsp, modelIndex, entities, starts, settings.geometry, campaign != NULL ) ) {
		return false;
	}
	retainedLightSet_t lights;
	ambientLight_t	   ambient;
	if ( materials != NULL && modelIndex == 0 ) {
		bspModel_t world;
		if ( !bsp.ReadModel( 0, world ) || !DecodeAmbientLight( entities, world, ambient ) ) {
			common->Warning( "jkxQ3Convert: invalid worldspawn ambient lighting or world bounds" );
			return false;
		}
		settings.ambient = &ambient;
		lightSettings_t lightSettings;
		lightSettings.limits				   = entitySettings.limits;
		lightSettings.limits.maximumReferences = settings.geometry.limits.maximumReferences;
		lightSettings.q3map2TargetCompatibility = true;
		const uint64_t sourceHeld =
			uint64_t( bsp.FileBytes( ) ) + uint64_t( starts.NumAllocated( ) ) * sizeof( mapStart_t );
		if ( !lights.Open( entities, sourceHeld, lightSettings ) ) {
			common->Warning( "jkxQ3Convert: retained light export failed (%d, entity %d)",
							 int( lights.Diagnostic( ).error ), lights.Diagnostic( ).sourceEntity );
			return false;
		}
		for ( int index = 0; index < lights.Count( ); ++index ) {
			const retainedLight_t &light = *lights.Light( index );
			if ( light.ambiguousTargetResolved ) {
				common->Warning( "jkxQ3Convert: source light %d has an ambiguous target; selected entity %d by the "
								 "q3map2 first-exact compatibility rule",
								 light.sourceEntity, light.targetEntity );
			}
			if ( light.missingTargetFallback ) {
				const entityString_t &target = *entities.Find( light.sourceEntity, "target" );
				common->Warning(
					"jkxQ3Convert: source light %d target '%.*s' is absent; exported as a point at its authored origin",
					light.sourceEntity, Min( target.length, 96 ), entities.StringData( target ) );
			}
		}
		const uint64_t lightStorage = uint64_t( lights.Count( ) + 16 ) * sizeof( retainedLight_t );
		if ( lightStorage >= settings.geometry.limits.memoryLimit ) {
			common->Warning( "jkxQ3Convert: retained lights exhaust scene working memory" );
			return false;
		}
		settings.geometry.limits.memoryLimit -= size_t( lightStorage );
		settings.geometry.limits.maximumReferences -= lights.Diagnostic( ).references;
		settings.retainedLights = &lights;
		settings.pointTrim		= pointTrim;
		settings.spotTrim		= spotTrim;
		settings.projectorAreas = projectorAreas;
		settings.worldTriangles = worldTriangles;
		settings.inlineWorld	= inlineWorld;
		settings.bakeOnlyPoints = bakeOnlyPoints;
	}
	settings.entities	= &entities;
	settings.surfaceSource = &bsp;
	settings.starts		= starts.Ptr( );
	settings.startCount = starts.Num( );
	settings.fogs		   = fogs;
	settings.fogCount	   = fogCount;
	settings.surfaceLights	   = surfaceLights;
	settings.surfaceLightCount = surfaceLightCount;
	settings.groupPoints	   = groupPoints;
	settings.suns			 = suns;
	settings.sunCount		 = sunCount;
	settings.structuralCells = materials != NULL;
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
	settings.assetNamespace	 = outputNamespace.assets;
	const idStr base		 = idStr( outputNamespace.maps ) + "/" + stem;
	idStr		outputs[ 5 ];
	outputs[ 0 ] = outputNamespace.Assets( "materials" ) + stem + ".mtr";
	outputs[ 1 ] = idStr( "maps/" ) + base + ".map";
	outputs[ 2 ] = idStr( "maps/" ) + base + ".entities.json";
	outputs[ 3 ] = outputNamespace.Assets( "models" ) + stem + ".lwo";
	outputs[ 4 ] = idStr( "maps/" ) + base + ".script";
	if ( campaign == NULL && idStr::Icmp( stem, "pit" ) == 0 && idStr::Icmp( outputNamespace.maps, "jk2" ) == 0 ) {
		settings.jk2TavionDuel		 = true;
		settings.jk2PlayerDefinition = "player_pit";
	}
	if ( campaign != NULL ) {
		if ( campaign->playerDefinition != NULL &&
			 strcmp( sourceHash, "fc08f6e381a374b6df84a6613392b93b5c944dafb75accce9b0d09fd5a023ee6" ) != 0 &&
			 strcmp( sourceHash, "7758dd300182c96fc99bba3aa65ef2fba48daacf77d10a66af3c98429725fa48" ) != 0 ) {
			common->Warning( "jkxQ3Convert: JK2 player selection requires a pinned retail Kejim BSP" );
			return false;
		}
		settings.jk2PlayerDefinition = campaign->playerDefinition;
		settings.jk2Campaign	   = true;
		settings.campaignModelStem = stem;
		settings.scriptRunners	   = campaign->entries.Ptr( );
		settings.scriptRunnerCount = campaign->entries.Num( );
	}
	idStr	  pending[ 5 ];
	const int count = campaign != NULL && campaign->script.Length( ) > 0 ? 5 : ( withModel ? 4 : 3 );
	for ( int i = 0; i < count; ++i ) {
		pending[ i ] = i == 1 && projectorAreas != NULL ? idStr( "maps/" ) + base + "_area_pending.map"
														: outputs[ i ] + ".pending";
		if ( fileSystem->ReadFile( outputs[ i ], NULL ) >= 0 || fileSystem->ReadFile( pending[ i ], NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: output set already exists: %s", outputs[ i ].c_str( ) );
			return false;
		}
	}
	const idStr prefix			   = outputNamespace.Assets( "textures" ) + stem + "/collision";
	settings.materialPrefix = prefix.c_str( );
	const idStr surfaceLightPrefix = outputNamespace.Assets( "lights" ) + stem;
	settings.surfaceLightPrefix	   = surfaceLightPrefix.c_str( );
	settings.skipProvisionalRamps  = skipProvisionalRamps;
	settings.renderModel	= withModel ? outputs[ 3 ].c_str( ) : NULL;
	mapReport_t materialReport;
	mapReport_t mapReport;
	mapReport_t entityReport;
	idList<bool> sprites;
	if ( withModel && materials != NULL ) {
		sprites.SetNum( materialCount );
		for ( int i = 0; i < materialCount; ++i ) {
			const idMaterial *material =
				materials[ i ] != NULL ? declManager->FindMaterial( materials[ i ], false ) : NULL;
			sprites[ i ] = material != NULL && material->Deform( ) == DFRM_SPRITE;
		}
	}
	lwoReport_t modelReport;
	bool		success = true;
	int			created = 0;
	for ( int i = 0; i < count && success; ++i ) {
		idFileLocal file( fileSystem->OpenFileWrite( pending[ i ] ) );
		if ( static_cast<idFile *>( file ) == NULL ) {
			common->Warning( "jkxQ3Convert: cannot open pending output %s", pending[ i ].c_str( ) );
			success = false;
			break;
		}
		++created;
		settings.outputLimit = remainingOutput;
		if ( i == 0 ) {
			success = WriteCollisionMaterials( *static_cast<idFile *>( file ), settings, materialReport );
			settings.geometry.limits.maximumReferences -= materialReport.references;
		} else if ( i == 1 ) {
			success = WriteCollisionMap( bsp, modelIndex, *static_cast<idFile *>( file ), settings, mapReport );
			if ( success && campaign != NULL && !campaign->ambienceEntities.IsEmpty( ) ) {
				const int length = campaign->ambienceEntities.Length( );
				success			 = uint64_t( length ) <= remainingOutput - mapReport.bytesWritten &&
								   file->Write( campaign->ambienceEntities.c_str( ), length ) == length;
				mapReport.bytesWritten += length;
			}
			settings.geometry.limits.maximumReferences -= mapReport.references;
		} else if ( i == 2 ) {
			success = WriteEntityProvenance( *static_cast<idFile *>( file ), settings, entityReport );
			settings.geometry.limits.maximumReferences -= entityReport.references;
		} else if ( i == 4 ) {
			const int length = campaign->script.Length( );
			success			 = uint64_t( length ) <= remainingOutput &&
							   file->Write( campaign->script.GetDataPtr( ), length ) == length;
		} else {
			lwoSettings_t modelSettings;
			modelSettings.geometry = settings.geometry;
			modelSettings.materialNames		= materials;
			modelSettings.materialNameCount = materialCount;
			modelSettings.spriteMaterials	= sprites.Ptr( );
			modelSettings.omitFogBoundaries = materials != NULL;
			modelSettings.outputLimit		= remainingOutput;
			success = WriteLwoModel( bsp, modelIndex, *static_cast<idFile *>( file ), modelSettings, modelReport );
		}
		if ( success ) {
			remainingOutput -= i == 0	? materialReport.bytesWritten
							   : i == 1 ? mapReport.bytesWritten
							   : i == 2 ? entityReport.bytesWritten
							   : i == 3 ? modelReport.bytesWritten
										: uint64_t( campaign->script.Length( ) );
			success = file->Sync( );
		}
	}
	if ( success && projectorAreas != NULL ) {
		idMapFile generated;
		if ( !generated.Parse( pending[ 1 ], true, false, false ) ) {
			common->Warning( "jkxQ3Convert: cannot parse pending native map for area verification: %s",
							 pending[ 1 ].c_str( ) );
			success = false;
		} else if ( generated.GetGeometryCRC( ) != projectorMapCRC ) {
			common->Warning( "jkxQ3Convert: generated map geometry does not match the native PROC (%u versus %u)",
							 generated.GetGeometryCRC( ), projectorMapCRC );
			success = false;
		}
	}
	int promoted = 0;
	for ( int i = 0; i < count && success; ++i ) {
		success = fileSystem->PromoteFile( pending[ i ], outputs[ i ] );
		if ( success ) {
			++promoted;
		}
	}
	if ( success ) {
		success = DeclManager_RegisterFile( outputs[ 0 ], DECL_MATERIAL );
		if ( !success ) {
			common->Warning( "jkxQ3Convert: generated map material file could not be registered" );
		}
	}
	if ( !success ) {
		for ( int i = 0; i < created; ++i ) {
			fileSystem->RemoveFileChecked( pending[ i ] );
		}
		for ( int i = 0; i < promoted; ++i ) {
			fileSystem->RemoveFileChecked( outputs[ i ] );
		}
		if ( modelReport.error == LWO_BAD_SPRITE ) {
			common->Warning( "jkxQ3Convert: source surface %d is not a supported billboard quad",
							 modelReport.geometry.sourceIndex );
		}
		common->Warning(
			"jkxQ3Convert: native map export failed (materials %d, map %d, geometry %d, entities %d, model %d)",
			int( materialReport.error ), int( mapReport.error ), int( mapReport.geometry.error ),
			int( entityReport.error ), int( modelReport.error ) );
		if ( mapReport.failedLightEntity >= 0 ) {
			common->Warning(
				"jkxQ3Convert: light trim trace failed at source light %d (sample/work limit, cancellation "
				"or invalid BSP)",
				mapReport.failedLightEntity );
		}
		return false;
	}
	if ( pointTrim != NULL ) {
		common->Printf( "jkxQ3Convert: trimmed %d point lights with %llu %s rays\n", mapReport.trimmedPointLights,
						static_cast<unsigned long long>( mapReport.pointRays ),
						worldTriangles != NULL ? "combined brush/triangle" : "world-brush" );
	}
	if ( groupPoints ) {
		common->Printf( "jkxQ3Convert: assigned %d overlapping authored lights to the subgroup\n",
						mapReport.groupedAuthoredLights );
	}
	if ( spotTrim != NULL ) {
		common->Printf( "jkxQ3Convert: trimmed %d spotlights (%d tilted caps) with %llu world-brush rays\n",
						mapReport.trimmedSpotlights, mapReport.tiltedSpotlights,
						static_cast<unsigned long long>( mapReport.spotlightRays ) );
	}
	if ( projectorAreas != NULL ) {
		common->Printf( "jkxQ3Convert: native areas trimmed %d spotlight volumes\n", mapReport.areaTrimmedSpotlights );
	}
	if ( bakeOnlyPoints ) {
		common->Printf( "jkxQ3Convert: tagged %d static point lights for grid capture only\n",
						mapReport.bakeOnlyPointLights );
	}
	if ( mapReport.structuralBrushes > 0 ) {
		common->Printf( "jkxQ3Convert: reconstructed %d structural brushes from source BSP leaves\n",
						mapReport.structuralBrushes );
	}
	if ( settings.retainedLights != NULL ) {
		common->Printf( "jkxQ3Convert: emitted %d retained source lights\n", mapReport.retainedLights );
	}
	common->Printf( "jkxQ3Convert: wrote %s (%d brushes: %d opaque, %d non-opaque solid, %d filtered)\n",
					outputs[ 1 ].c_str( ), mapReport.brushes, mapReport.opaqueBrushes, mapReport.nonOpaqueBrushes,
					mapReport.filteredBrushes );
	common->Printf( "jkxQ3Convert: %d non-collision brushes, %d source portal volumes reported; native portals, "
					"surface collision, campaign entities and material conversion remain unqualified.\n",
					mapReport.nonCollisionBrushes, mapReport.sourceAreaPortals );
	common->Printf(
		"jkxQ3Convert: retained %d source entities / %d ordered pairs in %s; exported %d player-start markers.\n",
		entities.Count( ), entities.PairCount( ), outputs[ 2 ].c_str( ), mapReport.playerStarts );
	return true;
}

static uint64_t PathMemory( const idList<idStr> &paths ) {
	uint64_t memory = uint64_t( paths.NumAllocated( ) ) * sizeof( idStr );
	for ( int i = 0; i < paths.Num( ); ++i ) {
		memory += uint64_t( paths[ i ].Allocated( ) );
	}
	return memory;
}

static bool ReadSceneFogParameters( const shaderLibrary_t &library, const char *name, uint64_t &remainingWork,
									float color[ 3 ], float &depth ) {
	const libraryDefinition_t *definition = library.Definition( library.Find( name ) );
	if ( definition == NULL ) {
		return false;
	}
	const libraryFile_t	 *file	 = library.File( definition->file );
	const shaderRecord_t *record = file != NULL ? file->view.Shader( definition->shader ) : NULL;
	if ( record == NULL || uint64_t( record->directiveCount ) > remainingWork ) {
		return false;
	}
	remainingWork -= uint64_t( record->directiveCount );
	int fogDirective = -1;
	for ( int i = 0; i < record->directiveCount; ++i ) {
		const int				 index	   = record->firstDirective + i;
		const shaderDirective_t *directive = file->view.Directive( index );
		if ( directive->stage != -1 || !file->view.Equal( directive->firstToken, "fogparms" ) ) {
			continue;
		}
		if ( fogDirective != -1 ) {
			return false;
		}
		fogDirective = index;
	}
	return DecodeShaderFogParameters( file->view, fogDirective, color, depth ) && depth > 1;
}

static bool PrepareFogs( const bspView_t &bsp, const bspModel_t &model, const shaderLibrary_t &library,
						 uint64_t &remainingWork, idList<mapFog_t> &fogs ) {
	const int count = bsp.RecordCount( LUMP_FOGS );
	for ( int i = 0; i < count; ++i ) {
		bspFog_t source;
		if ( remainingWork == 0 || !bsp.ReadFog( i, source ) ) {
			return false;
		}
		--remainingWork;
		const bool global = source.brush == -1;
		if ( !global && ( source.brush < model.firstBrush || source.brush - model.firstBrush >= model.brushCount ) ) {
			continue;
		}
		fogVolume_t volume;
		if ( fogs.Num( ) >= 1024 || !DecodeFogVolume( bsp, i, volume ) ) {
			common->Warning( "jkxQ3Convert: fog %d has unsupported bounds", i );
			return false;
		}
		int	  zAxis = 2;
		float sign	= 1;
		if ( volume.hasEntryPlane ) {
			zAxis = -1;
			for ( int axis = 0; axis < 3; ++axis ) {
				const float normal = volume.entryPlane.normal[ axis ];
				if ( normal == 0 ) {
					continue;
				}
				if ( zAxis != -1 || ( normal != -1 && normal != 1 ) ) {
					common->Warning( "jkxQ3Convert: fog %d has a non-axial entry plane", i );
					return false;
				}
				zAxis = axis;
				sign  = normal;
			}
			if ( zAxis == -1 || sign * volume.bounds[ sign > 0 ? 1 : 0 ][ zAxis ] != volume.entryPlane.distance ) {
				common->Warning( "jkxQ3Convert: fog %d entry plane is not on its bounding box", i );
				return false;
			}
		} else {
			common->Printf( "jkxQ3Convert: fog %d shader '%s' uses a native box approximation (%s)\n", i, source.shader,
							global ? "global fog bounded by the selected model" : "no authored entry plane" );
		}
		mapFog_t fog = { };
		if ( !ReadSceneFogParameters( library, source.shader, remainingWork, fog.color, fog.depth ) ) {
			common->Warning( "jkxQ3Convert: fog %d shader '%s' needs valid fog parameters and depth above 1", i,
							 source.shader );
			return false;
		}
		fog.sourceFog		= i;
		const int axes[ 3 ] = { ( zAxis + 1 ) % 3, ( zAxis + 2 ) % 3, zAxis };
		for ( int axis = 0; axis < 3; ++axis ) {
			const int	 world	= axes[ axis ];
			const double low	= global ? model.minimum[ world ] : volume.bounds[ 0 ][ world ];
			const double high	= global ? model.maximum[ world ] : volume.bounds[ 1 ][ world ];
			fog.origin[ world ] = float( ( low + high ) * .5 );
			fog.radius[ axis ]	= float( ( high - low ) * .5 );
			if ( fog.radius[ axis ] <= 0 || !bspView_t::FloatIsFinite( fog.radius[ axis ] ) ) {
				return false;
			}
			fog.rotation[ axis * 3 + world ] = axis == 0 ? 1 : sign;
		}
		fogs.Append( fog );
	}
	return true;
}

static const int MAX_SCENE_SUNS = 64;
static const int MAX_SCENE_SKY_FILLS = 64;

static bool CollectSunLights( const shaderView_t &source, int shader, const bspModel_t &world, const char *name,
							  uint64_t &remainingWork, idList<sunLight_t> &suns ) {
	const shaderRecord_t *record = source.Shader( shader );
	for ( int i = 0; i < record->directiveCount; ++i ) {
		if ( remainingWork == 0 ) {
			common->Warning( "jkxQ3Convert: sun directive work budget exhausted" );
			return false;
		}
		--remainingWork;
		const int				   index = record->firstDirective + i;
		const shaderLightingKind_t kind	 = source.LightingKind( index );
		if ( kind == SHADER_LIGHT_SUN_EXT ) {
			common->Warning( "jkxQ3Convert: unsupported q3map_sunExt in '%s'", name );
		}
		if ( kind != SHADER_LIGHT_SUN ) {
			continue;
		}
		sunLight_t sun;
		if ( !DecodeSunLight( source, index, world, sun ) ) {
			common->Warning( "jkxQ3Convert: invalid q3map_sun in '%s', line %d", name,
							 source.Token( source.Directive( index )->firstToken )->line );
			return false;
		}
		if ( uint64_t( suns.Num( ) ) > remainingWork ) {
			common->Warning( "jkxQ3Convert: sun deduplication work budget exhausted" );
			return false;
		}
		remainingWork -= uint64_t( suns.Num( ) );
		bool duplicate = false;
		for ( int candidate = 0; candidate < suns.Num( ); ++candidate ) {
			const sunLight_t &existing = suns[ candidate ];
			if ( memcmp( sun.color, existing.color, sizeof( sun.color ) ) == 0 &&
				 memcmp( sun.direction, existing.direction, sizeof( sun.direction ) ) == 0 ) {
				duplicate = true;
				break;
			}
		}
		if ( !duplicate ) {
			if ( suns.Num( ) >= MAX_SCENE_SUNS ) {
				common->Warning( "jkxQ3Convert: unique sun count exceeds %d", MAX_SCENE_SUNS );
				return false;
			}
			suns.Append( sun );
		}
	}
	return true;
}

static const int MAX_SURFACE_LIGHTS = 8192;

struct surfaceEmission_t {
	float  intensity = 0;
	idVec3 color	 = idVec3( 1, 1, 1 );
	bool   supplementalGlow = false;
	int	   detail			= 1;
};

static bool ReadSurfaceEmission( assetSet_t &assets, const shaderView_t &shader, int index, const char *name,
								 const materialSettings_t &settings, uint64_t &work, uint64_t &imageWork,
								 surfaceEmission_t &emission ) {
	const int directive = shader.FindDirective( index, -1, "q3map_surfacelight" );
	if ( directive < 0 ) {
		return true;
	}
	const shaderDirective_t *line = shader.Directive( directive );
	if ( line->tokenCount != 2 || !shader.Number( line->firstToken + 1, emission.intensity ) ||
		 emission.intensity < 0 ) {
		return false;
	}
	char	  image[ 512 ];
	const int lightImage = shader.FindDirective( index, -1, "q3map_lightimage" );
	if ( lightImage >= 0 ) {
		const shaderDirective_t *imageLine = shader.Directive( lightImage );
		if ( imageLine->tokenCount != 2 || !shader.CopyToken( imageLine->firstToken + 1, image, sizeof( image ) ) ) {
			return false;
		}
	} else {
		idStr::Copynz( image, name, sizeof( image ) );
		const shaderRecord_t *record = shader.Shader( index );
		for ( int i = 0; i < record->directiveCount; ++i ) {
			if ( work == 0 ) {
				return false;
			}
			--work;
			const shaderDirective_t *stage = shader.Directive( record->firstDirective + i );
			if ( stage->stage >= 0 && stage->tokenCount >= 2 &&
				 ( shader.Equal( stage->firstToken, "map" ) || shader.Equal( stage->firstToken, "clampmap" ) ) &&
				 !shader.Equal( stage->firstToken + 1, "$lightmap" ) ) {
				if ( !shader.CopyToken( stage->firstToken + 1, image, sizeof( image ) ) ) {
					return false;
				}
				break;
			}
		}
	}
	if ( emission.intensity == 0 || idStr::Icmp( image, "$identitylight" ) == 0 ) {
		return true;
	}
	assetReference_t reference;
	if ( !assets.Image( image, reference ) ) {
		common->Warning( "jkxQ3Convert: missing surface emission image '%s'", image );
		return false;
	}
	if ( reference.builtin ) {
		return true;
	}
	idList<unsigned char> encoded;
	idList<byte>		  pixels;
	int					  width	 = 0;
	int					  height = 0;
	uint64_t			  peak	 = 0;
	if ( !ReadSourcePixels( assets, reference, settings.limits.memoryLimit, encoded, pixels, width, height, work, peak,
							imageWork, settings ) ) {
		return false;
	}
	const int count = pixels.Num( ) / 4;
	if ( count == 0 || uint64_t( count ) > imageWork ) {
		return false;
	}
	imageWork -= uint64_t( count );
	uint64_t sum[ 3 ] = { };
	for ( int i = 0; i < count; ++i ) {
		if ( ( i & 1023 ) == 0 && settings.limits.cancelled != NULL &&
			 settings.limits.cancelled( settings.limits.context ) ) {
			return false;
		}
		for ( int channel = 0; channel < 3; ++channel ) {
			sum[ channel ] += pixels[ i * 4 + channel ];
		}
	}
	for ( int channel = 0; channel < 3; ++channel ) {
		emission.color[ channel ] = float( double( sum[ channel ] ) / ( 255.0 * count ) );
	}
	return true;
}

static void FitSurfaceLightFootprint( const surfaceMesh_t &mesh, mapSurfaceLight_t &light ) {
	// Texture coordinates may be aligned to the world even on a rotated panel.
	// Fit the smallest enclosing rectangle from the authored triangle edges.
	// Keep the existing projected bounds for curved or densely tessellated faces.
	const idVec3 origin( light.origin[ 0 ], light.origin[ 1 ], light.origin[ 2 ] );
	const idVec3 normal( light.projector.direction[ 0 ], light.projector.direction[ 1 ],
						 light.projector.direction[ 2 ] );
	idVec3		 bestCenter = origin;
	idVec3		 bestRight( light.projector.right[ 0 ], light.projector.right[ 1 ], light.projector.right[ 2 ] );
	idVec3		 bestUp( light.projector.up[ 0 ], light.projector.up[ 1 ], light.projector.up[ 2 ] );
	float		 bestArea = bestRight.Length( ) * bestUp.Length( );
	if ( mesh.source.type == MST_PLANAR && mesh.indices.Num( ) <= 96 ) {
		for ( int i = 0; i < mesh.indices.Num( ); ++i ) {
			const meshVertex_t &a = mesh.vertices[ mesh.indices[ i ] ];
			const meshVertex_t &b = mesh.vertices[ mesh.indices[ i - i % 3 + ( i + 1 ) % 3 ] ];
			idVec3				right( b.xyz[ 0 ] - a.xyz[ 0 ], b.xyz[ 1 ] - a.xyz[ 1 ], b.xyz[ 2 ] - a.xyz[ 2 ] );
			right -= normal * ( right * normal );
			if ( right.Normalize( ) < 0.01f ) {
				continue;
			}
			const idVec3 up = right.Cross( normal );
			idBounds	 bounds;
			bounds.Clear( );
			for ( int j = 0; j < mesh.indices.Num( ); ++j ) {
				const meshVertex_t &vertex = mesh.vertices[ mesh.indices[ j ] ];
				const idVec3		delta  = idVec3( vertex.xyz[ 0 ], vertex.xyz[ 1 ], vertex.xyz[ 2 ] ) - origin;
				bounds.AddPoint( idVec3( delta * right, delta * up, 0 ) );
			}
			const idVec3 halfSize = ( bounds[ 1 ] - bounds[ 0 ] ) * 0.5f;
			const float	 area	  = ( halfSize.x + 0.01f ) * ( halfSize.y + 0.01f );
			if ( area >= bestArea || halfSize.x < 0.5f || halfSize.y < 0.5f ) {
				continue;
			}
			bestArea			= area;
			const idVec3 center = bounds.GetCenter( );
			bestCenter			= origin + right * center.x + up * center.y;
			bestRight			= right * ( halfSize.x + 0.01f );
			bestUp				= up * ( halfSize.y + 0.01f );
		}
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		light.projector.origin[ axis ] += bestCenter[ axis ] - origin[ axis ];
		light.origin[ axis ]		  = bestCenter[ axis ];
		light.projector.right[ axis ] = bestRight[ axis ];
		light.projector.up[ axis ]	  = bestUp[ axis ];
		light.flareCenter[ axis ] = bestCenter[ axis ];
		light.flareRight[ axis ]  = bestRight[ axis ];
		light.flareUp[ axis ]	  = bestUp[ axis ];
	}
}

static bool FindFixtureRecess( const bspView_t &bsp, const bspModel_t &model, const surfaceMesh_t &mesh,
							   const bspSettings_t &limits, uint64_t &work, mapSurfaceLight_t &light ) {
	const fixtureFlareSettings_t &fixture = *light.fixtureFlare;
	light.flareOffset					  = fixture.clearance + fixture.fallbackRecess;
	if ( !fixture.deriveRecess || mesh.source.type != MST_PLANAR || mesh.vertices.Num( ) > 96 ) {
		return true;
	}
	const idVec3 normal( light.projector.direction[ 0 ], light.projector.direction[ 1 ],
						 light.projector.direction[ 2 ] );
	const idVec3 origin( light.flareCenter[ 0 ], light.flareCenter[ 1 ], light.flareCenter[ 2 ] );
	idVec3		 right( light.flareRight[ 0 ], light.flareRight[ 1 ], light.flareRight[ 2 ] );
	idVec3		 up( light.flareUp[ 0 ], light.flareUp[ 1 ], light.flareUp[ 2 ] );
	const float	 halfWidth							 = right.Normalize( ) - 0.01f;
	const float	 halfHeight							 = up.Normalize( ) - 0.01f;
	const float	 edgeTolerance						 = 0.125f;
	const int	 maxDepth							 = 16;
	const int	 depthSteps							 = 8;
	float		 scores[ maxDepth * depthSteps + 1 ] = { };
	float		 depths[ maxDepth * depthSteps + 1 ] = { };
	for ( int i = 0; i < model.surfaceCount; ++i ) {
		if ( work == 0 || ( ( i & 255 ) == 0 && limits.cancelled != NULL && limits.cancelled( limits.context ) ) ) {
			return false;
		}
		--work;
		bspSurface_t surface;
		if ( !bsp.ReadSurface( model.firstSurface + i, surface ) ) {
			return false;
		}
		if ( surface.shader == mesh.source.shader || surface.type != MST_PLANAR || surface.vertexCount < 3 ) {
			continue;
		}
		bspVertex_t first;
		if ( !bsp.ReadVertex( surface.firstVertex, first ) ) {
			return false;
		}
		const idVec3 facing( first.normal[ 0 ], first.normal[ 1 ], first.normal[ 2 ] );
		const idVec3 start = idVec3( first.xyz[ 0 ], first.xyz[ 1 ], first.xyz[ 2 ] ) - origin;
		const float	 depth = start * normal;
		if ( facing * normal < 0.999f || depth <= edgeTolerance || depth > maxDepth + 0.05f ) {
			continue;
		}
		bspShader_t shader;
		if ( !bsp.ReadShader( surface.shader, shader ) ) {
			return false;
		}
		if ( ( shader.surfaceFlags & ( raven::SURF_NODRAW | raven::SURF_SKY ) ) != 0 ||
			 ( shader.contents & raven::CONTENTS_TRANSLUCENT ) != 0 ) {
			continue;
		}
		if ( uint64_t( surface.vertexCount ) > work ) {
			return false;
		}
		work -= surface.vertexCount;
		const int bin  = Min( maxDepth * depthSteps, int( depth * depthSteps + 0.5f ) );
		idVec3	  prev = start;
		for ( int j = 1; j <= surface.vertexCount; ++j ) {
			bspVertex_t vertex;
			if ( !bsp.ReadVertex( surface.firstVertex + j % surface.vertexCount, vertex ) ) {
				return false;
			}
			const idVec3 next = idVec3( vertex.xyz[ 0 ], vertex.xyz[ 1 ], vertex.xyz[ 2 ] ) - origin;
			const float	 r0	  = prev * right;
			const float	 r1	  = next * right;
			const float	 u0	  = prev * up;
			const float	 u1	  = next * up;
			float		 span = 0.0f;
			if ( fabsf( fabsf( r0 ) - halfWidth ) <= edgeTolerance && fabsf( r1 - r0 ) <= edgeTolerance ) {
				span = Min( Max( u0, u1 ), halfHeight ) - Max( Min( u0, u1 ), -halfHeight );
			} else if ( fabsf( fabsf( u0 ) - halfHeight ) <= edgeTolerance && fabsf( u1 - u0 ) <= edgeTolerance ) {
				span = Min( Max( r0, r1 ), halfWidth ) - Max( Min( r0, r1 ), -halfWidth );
			}
			if ( span >= 4.0f && fabsf( next * normal - depth ) <= edgeTolerance &&
				 fabsf( prev * normal - depth ) <= edgeTolerance ) {
				scores[ bin ] += span;
				depths[ bin ] = Max( depths[ bin ], depth );
			}
			prev = next;
		}
	}
	int	  best	   = 0;
	float runnerUp = 0.0f;
	for ( int i = 1; i <= maxDepth * depthSteps; ++i ) {
		if ( scores[ i ] > scores[ best ] ) {
			runnerUp = scores[ best ];
			best	 = i;
		} else {
			runnerUp = Max( runnerUp, scores[ i ] );
		}
	}
	if ( scores[ best ] >= 2.0f * Min( halfWidth, halfHeight ) && runnerUp < 0.8f * scores[ best ] ) {
		light.flareOffset = fixture.clearance + depths[ best ];
	}
	return true;
}

static bool BuildSurfaceLight( const surfaceMesh_t &mesh, const surfaceEmission_t &emission,
							   mapSurfaceLight_t &light ) {
	idVec3 weightedOrigin( 0, 0, 0 );
	idVec3 weightedNormal( 0, 0, 0 );
	idVec3 largestNormal( 0, 0, 0 );
	idVec3 tangent( 0, 0, 0 );
	float  area	   = 0;
	float  largest = 0;
	for ( int i = 0; i < mesh.indices.Num( ); i += 3 ) {
		const meshVertex_t &a = mesh.vertices[ mesh.indices[ i ] ];
		const meshVertex_t &b = mesh.vertices[ mesh.indices[ i + 1 ] ];
		const meshVertex_t &c = mesh.vertices[ mesh.indices[ i + 2 ] ];
		const idVec3		origin( a.xyz[ 0 ], a.xyz[ 1 ], a.xyz[ 2 ] );
		const idVec3		ab			 = idVec3( b.xyz[ 0 ], b.xyz[ 1 ], b.xyz[ 2 ] ) - origin;
		const idVec3		ac			 = idVec3( c.xyz[ 0 ], c.xyz[ 1 ], c.xyz[ 2 ] ) - origin;
		idVec3				normal		 = ac.Cross( ab );
		const float			triangleArea = normal.Normalize( ) * 0.5f;
		if ( triangleArea <= 0.000001f ) {
			continue;
		}
		const idVec3 authored( a.normal[ 0 ] + b.normal[ 0 ] + c.normal[ 0 ],
							   a.normal[ 1 ] + b.normal[ 1 ] + c.normal[ 1 ],
							   a.normal[ 2 ] + b.normal[ 2 ] + c.normal[ 2 ] );
		if ( normal * authored < 0 ) {
			normal = -normal;
		}
		area += triangleArea;
		weightedOrigin += ( origin + ( ab + ac ) / 3.0f ) * triangleArea;
		weightedNormal += normal * triangleArea;
		if ( triangleArea > largest ) {
			largest		   = triangleArea;
			largestNormal  = normal;
			const float t1 = b.st[ 1 ] - a.st[ 1 ];
			const float t2 = c.st[ 1 ] - a.st[ 1 ];
			tangent		   = ab * t2 - ac * t1;
		}
	}
	if ( !( area > 0 ) || !bspView_t::FloatIsFinite( area ) ) {
		return false;
	}
	const idVec3 center = weightedOrigin / area;
	if ( weightedNormal.Normalize( ) < area * 0.01f ) {
		weightedNormal = largestNormal;
	}
	tangent -= weightedNormal * ( tangent * weightedNormal );
	if ( tangent.Normalize( ) < 0.00001f ) {
		const idVec3 reference = fabsf( weightedNormal.z ) > 0.99f ? idVec3( 0, 1, 0 ) : idVec3( 0, 0, 1 );
		tangent				   = weightedNormal.Cross( reference );
		tangent.Normalize( );
	}
	const idVec3 up			   = tangent.Cross( weightedNormal );
	float		 halfWidth	   = 0.5f;
	float		 halfHeight	   = 0.5f;
	float		 forwardExtent = 0;
	for ( int i = 0; i < mesh.indices.Num( ); ++i ) {
		const meshVertex_t &vertex = mesh.vertices[ mesh.indices[ i ] ];
		const idVec3		offset = idVec3( vertex.xyz[ 0 ], vertex.xyz[ 1 ], vertex.xyz[ 2 ] ) - center;
		halfWidth				   = fmaxf( halfWidth, fabsf( tangent * offset ) + 0.01f );
		halfHeight				   = fmaxf( halfHeight, fabsf( up * offset ) + 0.01f );
		forwardExtent			   = fmaxf( forwardExtent, weightedNormal * offset );
	}
	const float range =
		float( fmin( 4096, fmax( 64, sqrt( double( emission.intensity ) * area / 3.141592653589793 ) ) ) );
	const float start = forwardExtent + 1;
	if ( !( start < range ) ) {
		return false;
	}
	light.sourceSurface			= mesh.sourceSurface;
	light.emittingArea			= area;
	light.apexOffset			= range;
	light.projector.nearDepth	= range + start;
	light.projector.targetDepth = range + start;
	light.projector.farDepth	= range * 2;
	for ( int axis = 0; axis < 3; ++axis ) {
		light.projector.origin[ axis ]	  = center[ axis ] - weightedNormal[ axis ] * range;
		light.origin[ axis ]			  = center[ axis ];
		light.projector.direction[ axis ] = weightedNormal[ axis ];
		light.projector.target[ axis ]	  = weightedNormal[ axis ] * light.projector.targetDepth;
		light.projector.start[ axis ]	  = light.projector.target[ axis ];
		light.projector.end[ axis ]		  = weightedNormal[ axis ] * light.projector.farDepth;
		light.projector.right[ axis ]	  = tangent[ axis ] * halfWidth;
		light.projector.up[ axis ]		  = up[ axis ] * halfHeight;
		light.color[ axis ]				  = emission.color[ axis ] * ( emission.intensity / 510.0f );
		if ( !bspView_t::FloatIsFinite( light.projector.origin[ axis ] ) ||
			 !bspView_t::FloatIsFinite( light.projector.right[ axis ] ) ||
			 !bspView_t::FloatIsFinite( light.projector.up[ axis ] ) ) {
			return false;
		}
	}
	return true;
}

struct surfaceOffsetOverride_t {
	int	  surface;
	float distance;
	bool  wallWash;
	bool  applied;
};

static bool ReadSurfaceOffsetOverrides( const char *sourceBsp, const bspView_t &bsp, const unsigned char *bytes,
										idList<surfaceOffsetOverride_t> &overrides ) {
	if ( sourceBsp == NULL ) {
		return true;
	}
	idStr source( sourceBsp );
	idStr basename;
	source.ExtractFileBase( basename );
	const idStr path = outputNamespace.Assets( "lights" ) + "surface_offsets/" + basename + ".txt";
	idFileLocal file( fileSystem->OpenFileRead( path, false ) );
	if ( static_cast<idFile *>( file ) == NULL ) {
		return true;
	}
	const int length = file->Length( );
	if ( length <= 0 || length > 65536 ) {
		return false;
	}
	idList<char> text;
	text.SetNum( length + 1 );
	if ( file->Read( text.Ptr( ), length ) != length ) {
		return false;
	}
	text[ length ] = '\0';
	idLexer lexer( LEXFL_NOERRORS | LEXFL_NOWARNINGS );
	idToken hash;
	if ( !lexer.LoadMemory( text.Ptr( ), length, path ) || !lexer.ExpectTokenString( "sha256" ) ||
		 !lexer.ReadToken( &hash ) || hash.Length( ) != 64 ) {
		return false;
	}
	unsigned char digest[ idCrypto::SHA256_DIGEST_BYTES ];
	idCrypto::SHA256( bytes, size_t( bsp.FileBytes( ) ), digest );
	const char hex[] = "0123456789abcdef";
	for ( int i = 0; i < idCrypto::SHA256_DIGEST_BYTES; ++i ) {
		if ( hash[ i * 2 ] != hex[ digest[ i ] >> 4 ] || hash[ i * 2 + 1 ] != hex[ digest[ i ] & 15 ] ) {
			return false;
		}
	}
	const int surfaceCount = bsp.RecordCount( LUMP_SURFACES );
	idToken	  token;
	while ( lexer.ReadToken( &token ) ) {
		const bool wallWash = token == "wallWash";
		if ( ( token != "surface" && !wallWash ) || overrides.Num( ) >= 1024 ) {
			return false;
		}
		surfaceOffsetOverride_t entry = { lexer.ParseInt( ), 0, wallWash, false };
		entry.distance				  = lexer.ParseFloat( );
		if ( lexer.HadError( ) || entry.surface < 0 || entry.surface >= surfaceCount ||
			 !bspView_t::FloatIsFinite( entry.distance ) || entry.distance < 0 || entry.distance > 10000 ) {
			return false;
		}
		for ( int i = 0; i < overrides.Num( ); ++i ) {
			if ( overrides[ i ].surface == entry.surface ) {
				return false;
			}
		}
		overrides.Append( entry );
	}
	return !lexer.HadError( );
}

static bool AimSurfaceLightAtAdjacentWall( const mapSurfaceLight_t &light, const surfaceLightSettings_t &profile,
										   const bspView_t &bsp, const bspModel_t &model,
										   const worldTriangleTrace_t *triangles, const bspSettings_t &limits,
										   uint64_t &work, float aim[ 3 ], float &padding ) {
	const idVec3 right( light.flareRight[ 0 ], light.flareRight[ 1 ], light.flareRight[ 2 ] );
	const idVec3 up( light.flareUp[ 0 ], light.flareUp[ 1 ], light.flareUp[ 2 ] );
	const float	 shortWidth = fminf( right.Length( ), up.Length( ) );
	if ( shortWidth <= 0 || fmaxf( right.Length( ), up.Length( ) ) < 3 * shortWidth ) {
		return true;
	}
	const idVec3 side	 = ( right.LengthSqr( ) < up.LengthSqr( ) ? right : up ) / shortWidth;
	const float	 reach	 = shortWidth + 12;
	double		 closest = 1;
	for ( int sign = -1; sign <= 1; sign += 2 ) {
		double start[ 3 ];
		double end[ 3 ];
		for ( int axis = 0; axis < 3; ++axis ) {
			start[ axis ] = light.origin[ axis ] + light.projector.direction[ axis ] * 16;
			end[ axis ]	  = start[ axis ] + side[ axis ] * reach * sign;
		}
		double fraction;
		if ( triangles != NULL ) {
			worldTriangleHit_t hit;
			if ( !triangles->Trace( start, end, light.sourceSurface, limits, work, hit ) ) {
				return false;
			}
			fraction = hit.fraction;
		} else {
			worldRay_t hit;
			if ( !TraceWorldRay( bsp, model, start, end, limits, work, hit ) ) {
				return false;
			}
			fraction = hit.startSolid ? 1 : hit.fraction;
		}
		if ( fraction > 0 && fraction < closest ) {
			closest = fraction;
			for ( int axis = 0; axis < 3; ++axis ) {
				aim[ axis ] = side[ axis ] * sign * profile.wallAimSlope;
			}
			padding = profile.wallAperturePadding;
		}
	}
	return true;
}

struct surfaceMaskImage_t {
	int							  shader		 = -1;
	int							  projectors	 = 0;
	int							  nonAffineFaces = 0;
	idList<byte>				  pixels;
	int							  width	 = 0;
	int							  height = 0;
	bool						  stripFalloff = false;
};

static float ChooseSurfaceMaskStrip( const surfaceMaskImage_t &mask, const float uv[ 2 ][ 3 ], int shortAxis ) {
	// Prefer the center, then try nearby offsets if a frame or seam occupies it.
	const float positions[]	 = { .5f, .45f, .55f, .4f, .6f, .35f, .65f, .3f, .7f };
	float		bestPosition = positions[ 0 ];
	int			best		 = 0;
	for ( const float position : positions ) {
		int brightness = 0;
		for ( int i = 0; i < 64; ++i ) {
			const float along = ( i + .5f ) / 64;
			const float u	  = uv[ 0 ][ 2 ] + uv[ 0 ][ shortAxis ] * position + uv[ 0 ][ 1 - shortAxis ] * along;
			const float v	  = uv[ 1 ][ 2 ] + uv[ 1 ][ shortAxis ] * position + uv[ 1 ][ 1 - shortAxis ] * along;
			const int	x	  = Min( mask.width - 1, int( ( u - floorf( u ) ) * mask.width ) );
			const int	y	  = Min( mask.height - 1, int( ( v - floorf( v ) ) * mask.height ) );
			brightness += mask.pixels[ ( y * mask.width + x ) * 4 ];
		}
		if ( brightness > best ) {
			best		 = brightness;
			bestPosition = position;
			if ( position == .5f && best >= 64 * 64 ) {
				break;
			}
		}
	}
	return bestPosition;
}

static void RestoreWallWashAperture( mapSurfaceLight_t &light ) {
	lightProjector_t &spot = light.projector;
	for ( int axis = 0; axis < 3; ++axis ) {
		spot.right[ axis ] = light.flareRight[ axis ] * spot.targetDepth / light.apexOffset;
		spot.up[ axis ]	   = light.flareUp[ axis ] * spot.targetDepth / light.apexOffset;
	}
}

static bool SurfaceMaskUV( const surfaceMesh_t &mesh, const mapSurfaceLight_t &light, float uv[ 2 ][ 3 ] ) {
	// Some compiled light panels have vertices snapped independently to the BSP grid.
	const float				planeTolerance = light.supplementalGlow && mesh.source.type == MST_PLANAR ? 0.125f : 0.01f;
	const lightProjector_t &spot = light.projector;
	const idVec3			origin( spot.origin[ 0 ], spot.origin[ 1 ], spot.origin[ 2 ] );
	const idVec3			forward( spot.direction[ 0 ], spot.direction[ 1 ], spot.direction[ 2 ] );
	const idVec3			right( spot.right[ 0 ], spot.right[ 1 ], spot.right[ 2 ] );
	const idVec3			up( spot.up[ 0 ], spot.up[ 1 ], spot.up[ 2 ] );
	const idVec3			target( spot.target[ 0 ], spot.target[ 1 ], spot.target[ 2 ] );
	const float				targetDepth = target * forward;
	if ( targetDepth <= 0 ) {
		return false;
	}

	// Solve the authored affine UV basis from the largest source triangle.
	float largestArea = 0;
	int	  triangle	  = -1;
	for ( int i = 0; i < mesh.indices.Num( ); i += 3 ) {
		const float *aXYZ = mesh.vertices[ mesh.indices[ i ] ].xyz;
		const idVec3 a( aXYZ[ 0 ], aXYZ[ 1 ], aXYZ[ 2 ] );
		const float *bXYZ = mesh.vertices[ mesh.indices[ i + 1 ] ].xyz;
		const idVec3 b( bXYZ[ 0 ], bXYZ[ 1 ], bXYZ[ 2 ] );
		const float *cXYZ = mesh.vertices[ mesh.indices[ i + 2 ] ].xyz;
		const idVec3 c( cXYZ[ 0 ], cXYZ[ 1 ], cXYZ[ 2 ] );
		const float	 area = ( b - a ).Cross( c - a ).LengthSqr( );
		if ( area > largestArea ) {
			triangle	= i;
			largestArea = area;
		}
	}
	if ( triangle < 0 ) {
		return false;
	}
	const meshVertex_t &first  = mesh.vertices[ mesh.indices[ triangle ] ];
	const meshVertex_t &second = mesh.vertices[ mesh.indices[ triangle + 1 ] ];
	const meshVertex_t &third  = mesh.vertices[ mesh.indices[ triangle + 2 ] ];
	const idVec3		a( first.xyz[ 0 ], first.xyz[ 1 ], first.xyz[ 2 ] );
	const idVec3		ab			= idVec3( second.xyz[ 0 ], second.xyz[ 1 ], second.xyz[ 2 ] ) - a;
	const idVec3		ac			= idVec3( third.xyz[ 0 ], third.xyz[ 1 ], third.xyz[ 2 ] ) - a;
	const idVec3		normal		= ab.Cross( ac );
	const idVec3		gradientB	= ac.Cross( normal ) / largestArea;
	const idVec3		gradientC	= normal.Cross( ab ) / largestArea;
	const float			sourceDepth = ( a - origin ) * forward;
	if ( sourceDepth <= 0 ) {
		return false;
	}

	// Sample the projection on the emitting plane, before the cone widens.
	// The renderer flips the projection's T axis relative to light_up.
	const float	 scale	= sourceDepth / targetDepth;
	const idVec3 corner = origin + ( target - right + up ) * scale;
	for ( int axis = 0; axis < 2; ++axis ) {
		const idVec3 gradient =
			gradientB * ( second.st[ axis ] - first.st[ axis ] ) + gradientC * ( third.st[ axis ] - first.st[ axis ] );
		uv[ axis ][ 0 ] = 2 * scale * ( gradient * right );
		uv[ axis ][ 1 ] = -2 * scale * ( gradient * up );
		uv[ axis ][ 2 ] = first.st[ axis ] + gradient * ( corner - a );
	}
	for ( int i = 0; i < mesh.vertices.Num( ); ++i ) {
		const meshVertex_t &vertex = mesh.vertices[ i ];
		const idVec3		point( vertex.xyz[ 0 ], vertex.xyz[ 1 ], vertex.xyz[ 2 ] );
		if ( fabsf( ( point - a ) * forward ) > planeTolerance ) {
			return false;
		}
		for ( int axis = 0; axis < 2; ++axis ) {
			const float uvValue = first.st[ axis ] +
								  ( ( point - a ) * gradientB ) * ( second.st[ axis ] - first.st[ axis ] ) +
								  ( ( point - a ) * gradientC ) * ( third.st[ axis ] - first.st[ axis ] );
			if ( fabsf( uvValue - vertex.st[ axis ] ) > .01f ) {
				return false;
			}
		}
	}
	return true;
}

static idVec3 SurfacePosition( const meshVertex_t &vertex ) {
	return idVec3( vertex.xyz[ 0 ], vertex.xyz[ 1 ], vertex.xyz[ 2 ] );
}

static idVec2 ProjectSurfacePosition( const lightProjector_t &spot, const idVec3 &position ) {
	const idVec3 origin( spot.origin[ 0 ], spot.origin[ 1 ], spot.origin[ 2 ] );
	const idVec3 direction( spot.direction[ 0 ], spot.direction[ 1 ], spot.direction[ 2 ] );
	const idVec3 target( spot.target[ 0 ], spot.target[ 1 ], spot.target[ 2 ] );
	const idVec3 right( spot.right[ 0 ], spot.right[ 1 ], spot.right[ 2 ] );
	const idVec3 up( spot.up[ 0 ], spot.up[ 1 ], spot.up[ 2 ] );
	const idVec3 offset = position - origin;
	const float	 depth	= offset * direction;
	if ( depth <= 0 || right.LengthSqr( ) <= 0 || up.LengthSqr( ) <= 0 ) {
		return idVec2( idMath::INFINITY, idMath::INFINITY );
	}
	const idVec3 aperture = offset * ( ( target * direction ) / depth ) - target;
	return idVec2( ( aperture * right ) / right.LengthSqr( ), ( aperture * up ) / up.LengthSqr( ) );
}

static bool PreservesSurfaceAperture( const surfaceMesh_t &mesh, const lightProjector_t &original,
									  const lightProjector_t &fitted ) {
	// Side fitting may remove space beyond an emitter, but must preserve the rays that carry its mask.
	const float tolerance = .01f;
	for ( int i = 0; i < mesh.vertices.Num( ); ++i ) {
		const idVec3 vertex = SurfacePosition( mesh.vertices[ i ] );
		const idVec2 before = ProjectSurfacePosition( original, vertex );
		const idVec2 after	= ProjectSurfacePosition( fitted, vertex );
		for ( int axis = 0; axis < 2; ++axis ) {
			if ( fabsf( after[ axis ] ) > Max( 1.0f, fabsf( before[ axis ] ) ) + tolerance ) {
				return false;
			}
		}
	}
	return true;
}

static bool NeedsCurvedProjection( const surfaceMesh_t &mesh, const mapSurfaceLight_t &light ) {
	if ( mesh.source.type == MST_PATCH ) {
		return true;
	}
	if ( mesh.source.type == MST_PLANAR ) {
		return false;
	}
	const idVec3 center( light.origin[ 0 ], light.origin[ 1 ], light.origin[ 2 ] );
	const idVec3 forward( light.projector.direction[ 0 ], light.projector.direction[ 1 ],
						  light.projector.direction[ 2 ] );
	for ( int i = 0; i < mesh.vertices.Num( ); ++i ) {
		if ( fabsf( ( SurfacePosition( mesh.vertices[ i ] ) - center ) * forward ) > .125f ) {
			return true;
		}
	}
	return false;
}

static bool FitCurvedSurfaceProjector( const surfaceMesh_t &mesh, int subdivisions, mapSurfaceLight_t &light ) {
	lightProjector_t &spot = light.projector;
	idVec3			  center( light.origin[ 0 ], light.origin[ 1 ], light.origin[ 2 ] );
	idVec3			  forward( spot.direction[ 0 ], spot.direction[ 1 ], spot.direction[ 2 ] );
	idVec3			  up( spot.up[ 0 ], spot.up[ 1 ], spot.up[ 2 ] );
	if ( mesh.source.type == MST_PATCH ) {
		const int columns	 = ( mesh.source.patchWidth - 1 ) / 2;
		const int rows		 = ( mesh.source.patchHeight - 1 ) / 2;
		const int stride	 = subdivisions + 1;
		const int column	 = columns * subdivisions / 2;
		const int row		 = rows * subdivisions / 2;
		const int tile		 = ( row / subdivisions ) * columns + column / subdivisions;
		const int base		 = tile * stride * stride;
		const int x			 = column % subdivisions;
		const int y			 = row % subdivisions;
		center				 = SurfacePosition( mesh.vertices[ base + y * stride + x ] );
		const idVec3 tangent = SurfacePosition( mesh.vertices[ base + y * stride + x + 1 ] ) -
							   SurfacePosition( mesh.vertices[ base + y * stride + Max( 0, x - 1 ) ] );
		up					 = SurfacePosition( mesh.vertices[ base + ( y + 1 ) * stride + x ] ) -
							   SurfacePosition( mesh.vertices[ base + Max( 0, y - 1 ) * stride + x ] );
		idVec3 normal		 = tangent.Cross( up );
		if ( normal.Normalize( ) > .001f ) {
			forward = normal * forward < 0 ? -normal : normal;
		}
	}
	up -= forward * ( up * forward );
	if ( up.Normalize( ) < .001f ) {
		return false;
	}
	const idVec3 right = forward.Cross( up );
	// Keep the virtual apex behind all emitting triangles, including deeper bends.
	float setback = 32.0f;
	for ( int i = 0; i < mesh.vertices.Num( ); ++i ) {
		setback = Max( setback, 4.0f - ( SurfacePosition( mesh.vertices[ i ] ) - center ) * forward );
	}
	const idVec3 apex		= center - forward * setback;
	float		 nearDepth	= setback;
	float		 halfWidth	= 0;
	float		 halfHeight = 0;
	for ( int i = 0; i < mesh.vertices.Num( ); ++i ) {
		const idVec3 relative = SurfacePosition( mesh.vertices[ i ] ) - apex;
		const float	 depth	  = relative * forward;
		const float	 scale	  = setback / depth;
		nearDepth			  = Max( nearDepth, depth );
		halfWidth			  = Max( halfWidth, fabsf( relative * right ) * scale );
		halfHeight			  = Max( halfHeight, fabsf( relative * up ) * scale );
	}
	// Curved setup projects the mask from the mesh before clipping the volume.
	// The tangent cap clears the entire housing so the lens cannot shadow itself.
	nearDepth += 1.0f;
	const float sourceRange = spot.farDepth - light.apexOffset;
	const float farDepth	= nearDepth + Min( sourceRange, 120.0f );
	light.apexOffset		= setback;
	spot.nearDepth			= nearDepth;
	spot.farDepth			= farDepth;
	spot.targetDepth		= setback;
	for ( int axis = 0; axis < 3; ++axis ) {
		light.origin[ axis ]   = center[ axis ];
		spot.origin[ axis ]	   = apex[ axis ];
		spot.direction[ axis ] = forward[ axis ];
		spot.target[ axis ]	   = forward[ axis ] * setback;
		spot.right[ axis ]	   = right[ axis ] * Max( .5f, halfWidth * 1.12f );
		spot.up[ axis ]		   = up[ axis ] * Max( .5f, halfHeight * 1.12f );
		spot.start[ axis ]	   = forward[ axis ] * nearDepth;
		spot.end[ axis ]	   = forward[ axis ] * farDepth;
	}
	return true;
}

struct projectedSurfaceVertex_t {
	float x;
	float y;
	float inverseDepth;
};

static bool RasterizeCurvedSurfaceMask( const surfaceMesh_t &mesh, const mapSurfaceLight_t &light,
										const surfaceMaskImage_t *source, const bspSettings_t &limits, uint64_t &work,
										idList<byte> &mask ) {
	constexpr int  size	   = surfaceRectangleMask_t::SIZE;
	constexpr int  pixels  = size * size;
	const uint64_t scratch = uint64_t( mesh.vertices.Num( ) ) * sizeof( projectedSurfaceVertex_t ) +
							 pixels * ( sizeof( float ) + sizeof( byte ) );
	if ( scratch > limits.memoryLimit || work < uint64_t( mesh.vertices.Num( ) ) + pixels ) {
		return false;
	}
	work -= uint64_t( mesh.vertices.Num( ) ) + pixels;
	const lightProjector_t			&spot = light.projector;
	const idVec3					 apex( spot.origin[ 0 ], spot.origin[ 1 ], spot.origin[ 2 ] );
	const idVec3					 right( spot.right[ 0 ], spot.right[ 1 ], spot.right[ 2 ] );
	const idVec3					 up( spot.up[ 0 ], spot.up[ 1 ], spot.up[ 2 ] );
	const idVec3					 forward( spot.direction[ 0 ], spot.direction[ 1 ], spot.direction[ 2 ] );
	const float						 horizontal = spot.targetDepth / right.LengthSqr( );
	const float						 vertical	= spot.targetDepth / up.LengthSqr( );
	idList<projectedSurfaceVertex_t> vertices;
	vertices.SetNum( mesh.vertices.Num( ) );
	for ( int i = 0; i < vertices.Num( ); ++i ) {
		const idVec3 relative = SurfacePosition( mesh.vertices[ i ] ) - apex;
		const float	 z		  = relative * forward;
		if ( z <= 0 ) {
			return false;
		}
		vertices[ i ] = { ( .5f + .5f * ( relative * right ) * horizontal / z ) * size,
						  ( .5f - .5f * ( relative * up ) * vertical / z ) * size, 1.0f / z };
	}
	idList<float> depth;
	depth.SetNum( pixels );
	mask.SetNum( pixels );
	memset( depth.Ptr( ), 0, pixels * sizeof( float ) );
	memset( mask.Ptr( ), 0, pixels );
	for ( int i = 0; i < mesh.indices.Num( ); i += 3 ) {
		if ( work == 0 || ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ) {
			return false;
		}
		--work;
		const int						ia			= mesh.indices[ i ];
		const int						ib			= mesh.indices[ i + 1 ];
		const int						ic			= mesh.indices[ i + 2 ];
		const projectedSurfaceVertex_t &a			= vertices[ ia ];
		const projectedSurfaceVertex_t &b			= vertices[ ib ];
		const projectedSurfaceVertex_t &c			= vertices[ ic ];
		const float						bx			= b.x - a.x;
		const float						by			= b.y - a.y;
		const float						cx			= c.x - a.x;
		const float						cy			= c.y - a.y;
		const float						determinant = bx * cy - by * cx;
		if ( fabsf( determinant ) < .0001f ) {
			continue;
		}
		const int left		= Max( 1, int( floorf( Min( a.x, Min( b.x, c.x ) ) ) ) );
		const int top		= Max( 1, int( floorf( Min( a.y, Min( b.y, c.y ) ) ) ) );
		const int rightEdge = Min( size - 2, int( ceilf( Max( a.x, Max( b.x, c.x ) ) ) ) );
		const int bottom	= Min( size - 2, int( ceilf( Max( a.y, Max( b.y, c.y ) ) ) ) );
		for ( int y = top; y <= bottom; ++y ) {
			for ( int x = left; x <= rightEdge; ++x ) {
				if ( work == 0 ) {
					return false;
				}
				--work;
				const float dx = x + .5f - a.x;
				const float dy = y + .5f - a.y;
				const float wb = ( dx * cy - dy * cx ) / determinant;
				const float wc = ( bx * dy - by * dx ) / determinant;
				const float wa = 1.0f - wb - wc;
				if ( Min( wa, Min( wb, wc ) ) < -.00001f ) {
					continue;
				}
				const float pa			 = wa * a.inverseDepth;
				const float pb			 = wb * b.inverseDepth;
				const float pc			 = wc * c.inverseDepth;
				const float inverseDepth = pa + pb + pc;
				const int	pixel		 = y * size + x;
				if ( inverseDepth <= depth[ pixel ] ) {
					continue;
				}
				depth[ pixel ] = inverseDepth;
				byte value	   = 255;
				if ( source != NULL ) {
					const float *uvA = mesh.vertices[ ia ].st;
					const float *uvB = mesh.vertices[ ib ].st;
					const float *uvC = mesh.vertices[ ic ].st;
					const float	 u	 = ( pa * uvA[ 0 ] + pb * uvB[ 0 ] + pc * uvC[ 0 ] ) / inverseDepth;
					const float	 v	 = ( pa * uvA[ 1 ] + pb * uvB[ 1 ] + pc * uvC[ 1 ] ) / inverseDepth;
					const int	 sx	 = Min( source->width - 1, int( ( u - floorf( u ) ) * source->width ) );
					const int	 sy	 = Min( source->height - 1, int( ( v - floorf( v ) ) * source->height ) );
					value			 = source->pixels[ ( sy * source->width + sx ) * 4 ];
				}
				mask[ pixel ] = value;
			}
		}
	}
	return true;
}

static const surfaceRectangleMask_t *FindSurfaceRectangleMask( const mapSurfaceLight_t		  &light,
															   idList<surfaceRectangleMask_t> &cache,
															   const bspSettings_t &limits, uint64_t &work ) {
	surfaceRectangleMask_t mask;
	if ( !SurfaceRectangleMaskBounds( light, mask.bounds ) ) {
		return NULL;
	}
	for ( int i = 0; i < cache.Num( ); ++i ) {
		if ( memcmp( cache[ i ].bounds, mask.bounds, sizeof( mask.bounds ) ) == 0 ) {
			return &cache[ i ];
		}
	}
	const uint64_t cost = 2 * surfaceRectangleMask_t::SIZE * 13;
	if ( work < cost || uint64_t( cache.Num( ) + 16 ) * sizeof( mask ) > limits.memoryLimit ||
		 ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ) {
		return NULL;
	}
	work -= cost;
	GenerateSurfaceRectangleMask( mask );
	return &cache[ cache.Append( mask ) ];
}

static bool WriteSurfaceRamp( idFile &file, const mapSurfaceLight_t &light, bool depth, const bspSettings_t &limits,
							  const surfaceMaskImage_t *mask, const float uv[ 2 ][ 3 ], uint64_t &imageWork,
							  int fadeAxis, const surfaceRectangleMask_t *rectangle, const idList<byte> *curvedMask ) {
	const int size		   = surfaceRectangleMask_t::SIZE;
	const int rows		   = depth ? 1 : size;
	byte	  header[ 18 ] = { };
	header[ 2 ]			   = 2;
	header[ 13 ]		   = 1;
	header[ 14 ]		   = depth ? 1 : 0;
	header[ 15 ]		   = depth ? 0 : 1;
	header[ 16 ]		   = 24;
	header[ 17 ]		   = 32;
	if ( file.Write( header, sizeof( header ) ) != sizeof( header ) ) {
		return false;
	}
	const lightProjector_t &spot = light.projector;
	const idVec3			end( spot.end[ 0 ], spot.end[ 1 ], spot.end[ 2 ] );
	const idVec3			forward( spot.direction[ 0 ], spot.direction[ 1 ], spot.direction[ 2 ] );
	const idVec3			right( spot.right[ 0 ], spot.right[ 1 ], spot.right[ 2 ] );
	const idVec3			up( spot.up[ 0 ], spot.up[ 1 ], spot.up[ 2 ] );
	const double			nearest	 = spot.nearDepth - light.apexOffset;
	double					furthest = spot.farDepth - light.apexOffset;
	const float				minimum	 = end * forward - ( fabsf( end * right ) + fabsf( end * up ) ) / spot.targetDepth;
	if ( minimum > 0 ) {
		furthest = fmin( furthest, double( end.LengthSqr( ) ) / minimum - light.apexOffset );
	}
	const double areaRadiusSquared = double( light.emittingArea ) / 3.141592653589793;
	const double halfWidth		   = right.Length( );
	const double halfHeight		   = up.Length( );
	const bool	 longWidth		   = mask != NULL && mask->stripFalloff && halfWidth >= 4 * halfHeight;
	const bool	 longHeight		   = mask != NULL && mask->stripFalloff && halfHeight >= 4 * halfWidth;
	idVec3		 target( spot.target[ 0 ], spot.target[ 1 ], spot.target[ 2 ] );
	if ( light.sourceOffsetApplied ) {
		// The virtual source sets direction. Keep falloff relative to the fixture.
		target += idVec3( spot.origin[ 0 ] - light.origin[ 0 ], spot.origin[ 1 ] - light.origin[ 1 ],
						  spot.origin[ 2 ] - light.origin[ 2 ] );
	}
	const double centerRight = halfWidth > 0 ? double( target * right ) / halfWidth : 0;
	const double centerUp	 = halfHeight > 0 ? double( target * up ) / halfHeight : 0;
	byte		 row[ size * 3 ];
	idList<byte> ramp;
	if ( mask != NULL ) {
		if ( uint64_t( size * size * 4 ) + mask->pixels.NumAllocated( ) > limits.memoryLimit ) {
			return false;
		}
		ramp.SetNum( size * size * 4 );
	}
	for ( int y = 0; y < rows; ++y ) {
		if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
			return false;
		}
		for ( int x = 0; x < size; ++x ) {
			byte value = 0;
			if ( x != 0 && x != size - 1 && ( depth || ( y != 0 && y != size - 1 ) ) ) {
				const double u		  = ( x + 0.5 ) / size;
				const double v		  = ( y + 0.5 ) / size;
				const double dz		  = nearest + u * ( furthest - nearest );
				const double dx		  = longWidth ? 0 : ( 2 * u - 1 ) * halfWidth + centerRight;
				const double dy		  = longHeight ? 0 : ( 2 * v - 1 ) * halfHeight - centerUp;
				const double response = depth
											? areaRadiusSquared / ( areaRadiusSquared + dz * dz )
											: pow( areaRadiusSquared / ( areaRadiusSquared + dx * dx + dy * dy ), 1.5 );
				double		 sideFade = 1;
				if ( fadeAxis >= 0 ) {
					const double coordinate = fadeAxis == 0 ? u : v;
					const double edge		= fmin( 1, fmin( coordinate, 1 - coordinate ) / .14 );
					sideFade				= edge * edge * ( 3 - 2 * edge );
				}
				if ( rectangle != NULL ) {
					sideFade = double( rectangle->coverage[ 0 ][ x ] ) * rectangle->coverage[ 1 ][ y ] / ( 255 * 255 );
				}
				value = curvedMask != NULL ? ( *curvedMask )[ y * size + x ]
										   : byte( ( fadeAxis >= 0 ? 1 : response ) * sideFade * 255 + 0.5 );
			}
			row[ x * 3 ]	 = value;
			row[ x * 3 + 1 ] = value;
			row[ x * 3 + 2 ] = value;
			if ( mask != NULL ) {
				const int pixel	  = ( y * size + x ) * 4;
				ramp[ pixel ]	  = value;
				ramp[ pixel + 1 ] = value;
				ramp[ pixel + 2 ] = value;
				ramp[ pixel + 3 ] = 255;
			}
		}
		if ( mask == NULL && file.Write( row, sizeof( row ) ) != sizeof( row ) ) {
			return false;
		}
	}
	if ( mask != NULL ) {
		if ( !ComposeEmissionProjection( mask->pixels, mask->width, mask->height, ramp, size, size, uv, limits,
										 imageWork ) ) {
			return false;
		}
		for ( int y = 0; y < size; ++y ) {
			for ( int x = 0; x < size; ++x ) {
				const byte value = ramp[ ( y * size + x ) * 4 ];
				row[ x * 3 ]	 = value;
				row[ x * 3 + 1 ] = value;
				row[ x * 3 + 2 ] = value;
			}
			if ( file.Write( row, sizeof( row ) ) != sizeof( row ) ) {
				return false;
			}
		}
	}
	return true;
}

static bool ExportSurfaceRamps( const char *stem, const mapSurfaceLight_t &light, const bspSettings_t &limits,
								idList<idStr> &owned, uint64_t &output, uint64_t &imageWork,
								const surfaceMaskImage_t *mask, const float uv[ 2 ][ 3 ], int fadeAxis,
								const surfaceRectangleMask_t *rectangle, const idList<byte> *curvedMask ) {
	idStr prefix = outputNamespace.Assets( "lights" ) + stem + va( "/surface_light_%d", light.sourceSurface );
	if ( light.scopedToOwner ) {
		prefix += va( "_owner_%d", light.boundMoverEntity );
	}
	for ( int i = 0; i < 2; ++i ) {
		const uint64_t pixels = i == 0 ? 256 * 256 : 256;
		const uint64_t bytes  = pixels * 3 + 18;
		const idStr	   path	  = prefix + ( i == 0 ? "_xy.tga" : "_z.tga" );
		const idStr	   staged = path + ".pending";
		if ( output < bytes || imageWork < pixels * ( i == 0 && mask != NULL ? 6 : 1 ) ||
			 fileSystem->ReadFile( path, NULL ) >= 0 || fileSystem->ReadFile( staged, NULL ) >= 0 ) {
			return false;
		}
		bool written;
		{
			idFileLocal file( fileSystem->OpenFileWrite( staged ) );
			written =
				static_cast<idFile *>( file ) != NULL &&
				WriteSurfaceRamp( *file, light, i != 0, limits, i == 0 ? mask : NULL, uv, imageWork,
								  i == 0 ? fadeAxis : -1, i == 0 ? rectangle : NULL, i == 0 ? curvedMask : NULL ) &&
				file->Sync( );
		}
		if ( !written || !fileSystem->PromoteFile( staged, path ) ) {
			fileSystem->RemoveFileChecked( staged );
			return false;
		}
		output -= bytes;
		imageWork -= pixels;
		owned.Append( path );
	}
	return true;
}

static bool RefreshFileSlotAvailable( const idStr &path ) {
	return fileSystem->ReadFile( path, NULL ) < 0 && fileSystem->ReadFile( path + ".pending", NULL ) < 0;
}

static bool CopyRefreshFile( const idStr &inputPath, const idStr &output, int sizeLimit, bool required,
							 idList<idStr> &owned ) {
	if ( !RefreshFileSlotAvailable( output ) ) {
		return false;
	}
	idFileLocal input( fileSystem->OpenFileRead( inputPath, false ) );
	if ( static_cast<idFile *>( input ) == NULL ) {
		return !required;
	}
	const int size = input->Length( );
	if ( size <= 0 || size > sizeLimit ) {
		return false;
	}
	const idStr pending = output + ".pending";
	bool		success;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		success = static_cast<idFile *>( file ) != NULL;
		char buffer[ 16384 ];
		for ( int offset = 0; success && offset < size; ) {
			const int count = Min( size - offset, int( sizeof( buffer ) ) );
			success			= input->Read( buffer, count ) == count && file->Write( buffer, count ) == count;
			offset += count;
		}
		success = success && file->Sync( );
	}
	if ( !success || !fileSystem->PromoteFile( pending, output ) ) {
		fileSystem->RemoveFileChecked( pending );
		return false;
	}
	owned.Append( output );
	return true;
}

static bool RefreshCompanionSlotsAvailable( const idStr &outputBase ) {
	return RefreshFileSlotAvailable( outputBase + ".script" ) &&
		   RefreshFileSlotAvailable( outputBase + ".entities.json" );
}

static bool CopyRefreshCompanions( const idStr &inputBase, const idStr &outputBase, idList<idStr> &owned ) {
	return CopyRefreshFile( inputBase + ".script", outputBase + ".script", RUNNER_SCRIPT_LIMIT, false, owned ) &&
		   CopyRefreshFile( inputBase + ".entities.json", outputBase + ".entities.json", 64 * 1024 * 1024, true,
							owned );
}

static bool ValidateSurfaceRampMaterial( const char *name, bool allowProvisional ) {
	char normalized[ 512 ];
	if ( !archiveView_t::Normalize( name, normalized ) || strcmp( name, normalized ) != 0 ) {
		return false;
	}
	const idMaterial *material = declManager->FindMaterial( name, false );
	if ( material == NULL || material->TestMaterialFlag( MF_DEFAULTED ) ) {
		return false;
	}
	if ( allowProvisional && strcmp( material->GetDescription( ), PROVISIONAL_SURFACE_RAMP_DESCRIPTION ) == 0 ) {
		const idImage *falloff	  = material->LightFalloffImage( );
		const idImage *projection = material->GetNumStages( ) == 1 ? material->GetStage( 0 )->texture.image : NULL;
		return falloff != NULL && strcmp( falloff->GetName( ), "_white" ) == 0 && projection != NULL &&
			   strcmp( projection->GetName( ), "_white" ) == 0;
	}
	const idStr path = name;
	return fileSystem->ReadFile( path + "_xy.tga", NULL ) > 0 && fileSystem->ReadFile( path + "_z.tga", NULL ) > 0;
}

static bool ValidateRampMaterial( const char *name ) {
	return ValidateSurfaceRampMaterial( name, false );
}

static bool ValidateReplacedRampMaterial( const char *name ) {
	return ValidateSurfaceRampMaterial( name, true );
}

static bool PublishSurfaceRefresh( const char *stem, const idStr &inputBase, const idList<char> &original,
								   const idList<mapSurfaceLight_t> &lights, const mapScriptRunner_t *exitRamp,
								   bool allowKejimRamp, idList<idStr> &owned, size_t memoryLimit ) {
	const idStr	  prefix = outputNamespace.Assets( "lights" ) + stem;
	mapSettings_t settings;
	settings.geometry.limits.memoryLimit = memoryLimit;
	settings.surfaceLights				 = lights.Ptr( );
	settings.surfaceLightCount			 = lights.Num( );
	settings.surfaceLightPrefix			 = prefix.c_str( );
	settings.scriptRunners				 = exitRamp;
	settings.scriptRunnerCount			 = exitRamp != NULL ? 1 : 0;
	mapReport_t	  report;
	idFile_Memory entities;
	if ( !WriteSurfaceMapLights( entities, settings, report ) ) {
		return false;
	}
	const idStr outputBase		= outputNamespace.Map( stem );
	const idStr map				= outputBase + ".map";
	const idStr material		= outputNamespace.Assets( "materials" ) + stem + "_surface_lights.mtr";
	const idStr pendingMap		= map + ".pending";
	const idStr pendingMaterial = material + ".pending";
	// Preserved movers still require their real ramps. Replaced movers only
	// need evidence of the declared topology-pass material.
	bool ( *validateRamp )( const char * ) =
		exitRamp != NULL ? ValidateReplacedRampMaterial : ( allowKejimRamp ? ValidateRampMaterial : NULL );
	bool		success;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pendingMap ) );
		success = static_cast<idFile *>( file ) != NULL &&
				  SpliceSurfaceMapLights( original.Ptr( ), original.Num( ), entities.GetDataPtr( ), entities.Length( ),
										  *file, settings, validateRamp, report ) &&
				  file->Sync( );
	}
	const int refreshed = report.surfaceLightsRefreshed;
	if ( success ) {
		idFileLocal file( fileSystem->OpenFileWrite( pendingMaterial ) );
		success = static_cast<idFile *>( file ) != NULL && WriteSurfaceLightMaterials( *file, settings, report ) &&
				  file->Sync( );
	}
	if ( success && fileSystem->PromoteFile( pendingMaterial, material ) ) {
		owned.Append( material );
		if ( CopyRefreshCompanions( inputBase, outputBase, owned ) && fileSystem->PromoteFile( pendingMap, map ) ) {
			if ( exitRamp != NULL ) {
				common->Printf(
					"jkxQ3Convert: refreshed %d surface lights and attenuation ramps (2 mover-bound) in %s\n",
					refreshed, map.c_str( ) );
			} else {
				common->Printf( "jkxQ3Convert: refreshed %d world surface lights and attenuation ramps in %s\n",
								refreshed, map.c_str( ) );
			}
			return true;
		}
	}
	fileSystem->RemoveFileChecked( pendingMap );
	fileSystem->RemoveFileChecked( pendingMaterial );
	common->Warning( "jkxQ3Convert: surface-refresh rejected the map or could not publish outputs (%d)",
					 int( report.error ) );
	return false;
}

static bool CollectNativeStaticOccluders( const idMapFile &map, const bspSettings_t &limits, uint64_t &work,
										  idList<staticOccluderTriangle_t> &triangles, uint64_t &modelBytes ) {
	const idStr modelPrefix = outputNamespace.Assets( "models" );
	if ( gameEdit == NULL || renderModelManager == NULL || sessLocal.IsMapSpawned( ) ) {
		return false;
	}

	struct loadedOccluder_t {
		const char	  *path;
		idRenderModel *model;
	};

	idList<loadedOccluder_t> loaded;
	for ( int i = 1; i < map.GetNumEntities( ); ++i ) {
		if ( work == 0 || ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ) {
			return false;
		}
		--work;
		const idMapEntity *entity = map.GetEntity( i );
		const idDict	  &args	  = entity->epairs;
		const char		  *name	  = args.GetString( "name" );
		const char		  *path	  = args.GetString( "model" );
		if ( entity->GetNumPrimitives( ) != 0 || idStr::Icmp( args.GetString( "classname" ), "func_static" ) != 0 ||
			 idStr::Icmp( name, "q3_source_world" ) == 0 || idStr::Icmp( name, path ) == 0 ||
			 !idStr::CheckExtension( path, ".lwo" ) ||
			 idStr::Cmpn( path, modelPrefix.c_str( ), modelPrefix.Length( ) ) != 0 || args.GetBool( "inline" ) ||
			 args.GetBool( "hide" ) || args.GetBool( "start_off" ) || args.GetBool( "noshadows" ) ||
			 args.GetBool( "solid", "1" ) == false || args.FindKey( "bind" ) != NULL ||
			 args.FindKey( "skin" ) != NULL || args.FindKey( "shader" ) != NULL ||
			 args.FindKey( "script_init" ) != NULL || args.MatchPrefix( "target" ) != NULL ||
			 args.GetString( "source_targetname" )[ 0 ] != '\0' ||
			 args.GetString( "source_script_targetname" )[ 0 ] != '\0' ) {
			continue;
		}
		idRenderModel *model = NULL;
		for ( int j = 0; j < loaded.Num( ); ++j ) {
			if ( work == 0 ) {
				return false;
			}
			--work;
			if ( idStr::Cmp( path, loaded[ j ].path ) == 0 ) {
				model = loaded[ j ].model;
				break;
			}
		}
		if ( model == NULL ) {
			const uint64_t triangleBytes = uint64_t( triangles.NumAllocated( ) ) * sizeof( staticOccluderTriangle_t );
			const int	   size			 = fileSystem->ReadFile( path, NULL );
			if ( size <= 0 || size > 16 * 1024 * 1024 ||
				 uint64_t( size ) + modelBytes + triangleBytes > limits.memoryLimit ) {
				return false;
			}
			model = renderModelManager->CheckModel( path );
			if ( model == NULL || model->IsDefaultModel( ) || model->IsDynamicModel( ) != DM_STATIC ) {
				return false;
			}
			const int previousCapacity = loaded.NumAllocated( );
			if ( loaded.Num( ) == previousCapacity ) {
				const int capacity = Max( 16, previousCapacity * 2 );
				if ( modelBytes + triangleBytes + uint64_t( model->Memory( ) ) +
						 uint64_t( capacity ) * sizeof( loadedOccluder_t ) >
					 limits.memoryLimit ) {
					return false;
				}
				loaded.Resize( capacity );
				modelBytes += uint64_t( capacity - previousCapacity ) * sizeof( loadedOccluder_t );
			}
			modelBytes += uint64_t( model->Memory( ) );
			if ( modelBytes + triangleBytes > limits.memoryLimit ) {
				return false;
			}
			loaded.Append( { path, model } );
		}
		renderEntity_t placement = { };
		gameEdit->ParseSpawnArgsToRenderEntity( &args, &placement );
		for ( int j = 0; j < model->NumSurfaces( ); ++j ) {
			const modelSurface_t *surface = model->Surface( j );
			if ( surface == NULL || surface->shader == NULL || surface->geometry == NULL ||
				 surface->shader->TestMaterialFlag( MF_DEFAULTED ) || !surface->shader->IsDrawn( ) ||
				 surface->shader->Coverage( ) != MC_OPAQUE || surface->shader->Deform( ) != DFRM_NONE ||
				 !surface->shader->SurfaceCastsShadow( ) ) {
				continue;
			}
			const srfTriangles_t &mesh = *surface->geometry;
			if ( mesh.numIndexes < 0 || mesh.numIndexes % 3 != 0 || mesh.indexes == NULL || mesh.verts == NULL ||
				 uint64_t( mesh.numIndexes ) > work ) {
				return false;
			}
			work -= mesh.numIndexes;
			for ( int base = 0; base < mesh.numIndexes; base += 3 ) {
				if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
					return false;
				}
				if ( triangles.Num( ) >= 1000000 ) {
					return false;
				}
				if ( triangles.Num( ) == triangles.NumAllocated( ) ) {
					const int capacity = Min( 1000000, Max( 256, triangles.Num( ) * 2 ) );
					if ( modelBytes +
							 uint64_t( capacity + triangles.NumAllocated( ) ) * sizeof( staticOccluderTriangle_t ) >
						 limits.memoryLimit ) {
						return false;
					}
					triangles.Resize( capacity );
				}
				staticOccluderTriangle_t triangle;
				for ( int corner = 0; corner < 3; ++corner ) {
					const int vertex = mesh.indexes[ base + corner ];
					if ( vertex < 0 || vertex >= mesh.numVerts ) {
						return false;
					}
					const idVec3 world = mesh.verts[ vertex ].xyz * placement.axis + placement.origin;
					memcpy( triangle.points[ corner ], world.ToFloatPtr( ), sizeof( triangle.points[ corner ] ) );
				}
				triangles.Append( triangle );
			}
		}
	}
	return true;
}

static bool IsInlineSurfaceEmitter( const mapScriptRunner_t &runner ) {
	// Only the campaign branch which exports q3_mover_<source> from an
	// inline BSP model provides the native bind and source-local geometry.
	return runner.sourceEntity > 0 && runner.usableModel > 0 && runner.scriptedMover && !runner.slidingDoor &&
		   runner.scriptedModel[ 0 ] == '\0' && runner.alternateModel[ 0 ] == '\0';
}

static bool HasPlayerBryarSceneBundle( );

static bool HasPlayerE11SceneBundle( ) {
	static const char *const required[] = { "def/e11_player.def", "def/e11_view.def", "def/e11_effects.def",
											"models/jk2/e11_pickup.lwo" };
	for ( const char *path : required ) {
		if ( fileSystem->ReadFile( path, NULL ) <= 0 ) {
			common->Warning( "jkxQ3Convert: run jk2-player-e11 before enabling E-11 acquisition; missing '%s'", path );
			return false;
		}
	}
	return true;
}

// Dense ray grids can cast over a million rays on a retail map. Charge BSP and
// triangle traversal to a separate bounded work limit, with the same memory cap.
static const uint64_t DENSE_LIGHT_TRACE_REFERENCE_LIMIT = 1024ull * 1024ull * 1024ull;

static bool UsesDenseLightRays( const lightRaySettings_t *settings ) {
	return settings != NULL && PointTrimSegments( *settings ) > 4;
}

struct placedMd3Export_t {
	const mapScriptRunner_t &runner;
	assetSet_t				&assets;
	uint64_t				 held;
	uint64_t				&work;
	uint64_t				&output;
};

static bool ExportStaticMd3( const char *base, const char *member, const char *stem, idList<idStr> *published = NULL,
							 const char *entityModeShader = NULL, const placedMd3Export_t *placed = NULL );

static bool ExportPlacedModels( const char *base, const char *scene, assetSet_t &assets, campaignRunners_t &campaign,
								uint64_t externalMemory, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	for ( int i = 0; i < campaign.entries.Num( ); ++i ) {
		mapScriptRunner_t &runner = campaign.entries[ i ];
		if ( runner.placedSource[ 0 ] == '\0' ) {
			continue;
		}
		for ( int j = 0; j < i; ++j ) {
			if ( work == 0 ) {
				return false;
			}
			--work;
			const mapScriptRunner_t &previous = campaign.entries[ j ];
			if ( previous.placedModel[ 0 ] != '\0' && strcmp( runner.placedSource, previous.placedSource ) == 0 &&
				 memcmp( runner.placedScale, previous.placedScale, sizeof( runner.placedScale ) ) == 0 &&
				 memcmp( runner.placedAngles, previous.placedAngles, sizeof( runner.placedAngles ) ) == 0 ) {
				idStr::Copynz( runner.placedModel, previous.placedModel, sizeof( runner.placedModel ) );
				break;
			}
		}
		if ( runner.placedModel[ 0 ] != '\0' ) {
			continue;
		}
		const idStr				stem   = idStr( scene ) + va( "_prop_%d", runner.sourceEntity );
		const idStr				native = outputNamespace.Assets( "models" ) + stem + ".lwo";
		const placedMd3Export_t placed = { runner, assets, externalMemory + PathMemory( owned ), work, output };
		if ( size_t( native.Length( ) ) >= sizeof( runner.placedModel ) ||
			 !ExportStaticMd3( base, runner.placedSource, stem, &owned, NULL, &placed ) ) {
			common->Warning( "jkxQ3Convert: cannot export placed model source entity %d", runner.sourceEntity );
			return false;
		}
		idStr::Copynz( runner.placedModel, native, sizeof( runner.placedModel ) );
	}
	return true;
}

enum sceneAlphaProof_t {
	SCENE_ALPHA_UNCHECKED,
	SCENE_ALPHA_OPAQUE,
	SCENE_ALPHA_VARIABLE
};

static bool VerifySceneVertexAlpha( const bspView_t &bsp, const idList<int> &used, uint64_t &remainingWork,
									idList<sceneAlphaProof_t> &proof ) {
	proof.SetNum( used.Num( ) );
	for ( int i = 0; i < proof.Num( ); ++i ) {
		proof[ i ] = SCENE_ALPHA_UNCHECKED;
	}
	const int count = bsp.RecordCount( LUMP_SURFACES );
	if ( uint64_t( count ) > remainingWork ) {
		return false;
	}
	remainingWork -= uint64_t( count );
	for ( int i = 0; i < count; ++i ) {
		bspSurface_t surface;
		if ( !bsp.ReadSurface( i, surface ) || surface.shader < 0 || surface.shader >= proof.Num( ) ) {
			return false;
		}
		if ( used[ surface.shader ] == 0 || proof[ surface.shader ] == SCENE_ALPHA_VARIABLE ||
			 surface.type == MST_FLARE || surface.vertexCount == 0 ) {
			continue;
		}
		if ( uint64_t( surface.vertexCount ) > remainingWork ) {
			return false;
		}
		remainingWork -= uint64_t( surface.vertexCount );
		proof[ surface.shader ] = SCENE_ALPHA_OPAQUE;
		for ( int j = 0; j < surface.vertexCount; ++j ) {
			bspVertex_t vertex;
			if ( !bsp.ReadVertex( surface.firstVertex + j, vertex ) ) {
				return false;
			}
			// The native scene writer exports vertex color slot zero.
			if ( vertex.color[ 0 ][ 3 ] != 255 ) {
				proof[ surface.shader ] = SCENE_ALPHA_VARIABLE;
				break;
			}
		}
	}
	return true;
}

static bool BindWorldMirror( const bspView_t &bsp, const bspModel_t &world, int shaderIndex, uint64_t held,
							 uint64_t &work ) {
	idPlane	  plane;
	bool	  hasPlane	   = false;
	const int surfaceCount = bsp.RecordCount( LUMP_SURFACES );
	for ( int i = 0; i < surfaceCount; ++i ) {
		bspSurface_t surface;
		if ( work == 0 || !bsp.ReadSurface( i, surface ) ) {
			return false;
		}
		--work;
		if ( surface.shader != shaderIndex || surface.type == MST_FLARE ||
			 ( surface.type != MST_PATCH && surface.indexCount == 0 ) ) {
			continue;
		}
		// Native render-to-texture mirrors share the subview across uses of the
		// material. Only static, coplanar world faces can share this binding.
		if ( i < world.firstSurface || i - world.firstSurface >= world.surfaceCount || surface.type != MST_PLANAR ||
			 uint64_t( surface.indexCount ) > work ) {
			return false;
		}
		work -= uint64_t( surface.indexCount );
		for ( int j = 0; j < surface.indexCount; j += 3 ) {
			idVec3 points[ 3 ];
			for ( int corner = 0; corner < 3; ++corner ) {
				int			vertexIndex;
				bspVertex_t vertex;
				if ( !bsp.ReadIndex( surface.firstIndex + j + corner, vertexIndex ) ||
					 !bsp.ReadVertex( surface.firstVertex + vertexIndex, vertex ) ) {
					return false;
				}
				points[ corner ].Set( vertex.xyz[ 0 ], vertex.xyz[ 1 ], vertex.xyz[ 2 ] );
			}
			if ( !hasPlane ) {
				hasPlane = plane.FromPoints( points[ 0 ], points[ 1 ], points[ 2 ] );
			}
			if ( !hasPlane ) {
				continue;
			}
			for ( const idVec3 &point : points ) {
				if ( idMath::Fabs( plane.Distance( point ) ) > 0.125f ) {
					return false;
				}
			}
		}
	}
	entitySettings_t settings;
	if ( !hasPlane || held >= settings.limits.memoryLimit ) {
		return false;
	}
	settings.limits.memoryLimit -= size_t( held );
	settings.limits.maximumReferences = work;
	entityView_t entities;
	if ( !entities.Open( bsp, settings ) ) {
		return false;
	}
	work -= entities.Diagnostic( ).references;
	int matched = 0;
	for ( int i = 0; i < entities.Count( ); ++i ) {
		if ( work == 0 ) {
			return false;
		}
		--work;
		const entityString_t *classname = entities.Find( i, "classname" );
		if ( classname == NULL || !entities.Equal( *classname, "misc_portal_surface" ) ) {
			continue;
		}
		float origin[ 3 ];
		bool  found;
		if ( !entities.Vector( i, "origin", origin, found ) || !found ) {
			return false;
		}
		// Raven's portal lookup compares the authored entity to the render
		// plane with this 64-unit tolerance. A target selects a remote camera.
		if ( idMath::Fabs( plane.Distance( idVec3( origin[ 0 ], origin[ 1 ], origin[ 2 ] ) ) ) <= 64.0f ) {
			const entityString_t *target = entities.Find( i, "target" );
			if ( ( target != NULL && target->length != 0 ) || ++matched != 1 ) {
				return false;
			}
		}
	}
	return matched == 1;
}

static void ExportLitScene( const bspView_t &bsp, const unsigned char *bytes, int modelIndex, const char *stem,
							const char *retailBase, const lightRaySettings_t *pointTrim,
							const lightRaySettings_t *spotTrim, bool emitSurfaces, bool groupPoints, bool emitRunners,
							const char *projectorProc, uint32_t projectorMapCRC, bool inlineWorld, bool bakeOnlyPoints,
							const char *baseExitStem, bool trimWorldTriangles, const idList<char> *refreshMap = NULL,
							bool allowKejimRamp = false, const char *refreshInputBase = NULL,
							const idMapFile *staticOccluderMap = NULL, uint64_t staticMapBytes = 0,
							const mapScriptRunner_t *refreshRamp = NULL, const char *playerDefinition = NULL,
							bool skipProvisionalRamps = false, const char *sourceBsp = NULL,
							bool captionsOnly = false ) {
	if ( playerDefinition != NULL ) {
		const bool bryarOnly = idStr::Cmp( playerDefinition, "player_bryar" ) == 0;
		if ( !HasPlayerBryarSceneBundle( ) || ( !bryarOnly && !HasPlayerE11SceneBundle( ) ) ) {
			return;
		}
		if ( idStr::Cmp( playerDefinition, "player_kyle" ) == 0 &&
			 fileSystem->ReadFile( "def/kyle_presentation.def", NULL ) <= 0 ) {
			common->Warning( "jkxQ3Convert: run jk2-kyle-presentation before selecting Kyle" );
			return;
		}
	}
	bspModel_t model;
	if ( !bsp.ReadModel( modelIndex, model ) ) {
		return;
	}
	const int	   shaderCount = bsp.RecordCount( LUMP_SHADERS );
	const uint64_t tableBudget =
		uint64_t( shaderCount + 16 ) * ( sizeof( idStr ) * 2 + sizeof( const char * ) + sizeof( int ) * 2 +
										 sizeof( sceneAlphaProof_t ) + ( trimWorldTriangles ? sizeof( bool ) : 0 ) );
	const uint64_t fogBudget = uint64_t( 1024 + 16 ) * sizeof( mapFog_t );
	const uint64_t baseHeld =
		uint64_t( bsp.FileBytes( ) ) + tableBudget + fogBudget + staticMapBytes +
		uint64_t( MAX_SCENE_SUNS + MAX_SCENE_SKY_FILLS + 16 ) * sizeof( sunLight_t ) + 262144 +
		( emitSurfaces ? uint64_t( shaderCount + 16 ) * sizeof( surfaceEmission_t ) * ( refreshMap == NULL ? 2 : 1 ) +
							 uint64_t( MAX_SURFACE_LIGHTS + 16 ) * sizeof( mapSurfaceLight_t )
					   : 0 ) +
		( emitRunners ? RUNNER_SCRATCH_BYTES : 0 ) +
		( refreshMap != NULL ? uint64_t( refreshMap->NumAllocated( ) ) : 0 );
	if ( captionsOnly ) {
		assetSet_t		  assets;
		campaignRunners_t campaign;
		campaign.playerDefinition = playerDefinition;
		bspSettings_t captionLimits;
		uint64_t	  work = captionLimits.maximumReferences;
		idStrList	  owned;
		if ( !OpenSources( retailBase, assets, captionLimits ) ||
			 assets.MemoryBytes( ) + RUNNER_SCRATCH_BYTES + uint64_t( bsp.FileBytes( ) ) >= captionLimits.memoryLimit ||
			 !PrepareCampaignRunners( bsp, assets,
									  captionLimits.memoryLimit - assets.MemoryBytes( ) - RUNNER_SCRATCH_BYTES, work,
									  stem, baseExitStem, campaign ) ||
			 !ExportJK2SceneCaptions( assets, sourceBsp, stem, campaign.sounds, owned ) ) {
			for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
				fileSystem->RemoveFileChecked( owned[ i ] );
			}
			common->Warning( "jkxQ3Convert: JK2 scene caption refresh failed" );
		}
		return;
	}
	bspSettings_t  limits;
	if ( UsesDenseLightRays( pointTrim ) || UsesDenseLightRays( spotTrim ) ) {
		limits.maximumReferences = DENSE_LIGHT_TRACE_REFERENCE_LIMIT;
	}
	if ( baseHeld >= limits.memoryLimit || strlen( stem ) > 200 ) {
		common->Warning( "jkxQ3Convert: scene input/table budget or material namespace limit exceeded" );
		return;
	}
	limits.memoryLimit -= size_t( baseHeld );
	procAreaView_t projectorAreas;
	if ( projectorProc != NULL ) {
		idFileLocal			 file( refreshMap != NULL ? fileSystem->OpenFileRead( projectorProc, false )
													  : fileSystem->OpenExplicitFileRead( projectorProc ) );
		procAreaDiagnostic_t diagnostic;
		idList<procAreaBounds_t> compiledBounds;
		if ( static_cast<idFile *>( file ) == NULL ||
			 !ReadProcAreas( *file, projectorMapCRC, limits, projectorAreas, diagnostic,
							 inlineWorld ? &compiledBounds : NULL ) ) {
			common->Warning( "jkxQ3Convert: cannot use native PROC '%s' (error %d)", projectorProc,
							 int( diagnostic.error ) );
			return;
		}
		if ( inlineWorld && !HasCompiledAreaGeometry( compiledBounds ) ) {
			common->Warning( "jkxQ3Convert: inline world requires compiled area geometry in '%s'; recompile the map",
							 projectorProc );
			return;
		}
		limits.memoryLimit -= size_t( projectorAreas.StorageBytes( ) );
		limits.maximumReferences -= uint64_t( file->Length( ) ) + projectorAreas.NodeCount( );
	}
	int			   areaTrimmedSurfaces = 0;
	const uint64_t initialWork = uint64_t( model.surfaceCount ) * 2 + uint64_t( shaderCount ) * 32;
	if ( initialWork > limits.maximumReferences ) {
		common->Warning( "jkxQ3Convert: scene material inventory exceeds work budget" );
		return;
	}
	uint64_t			 remainingWork	 = limits.maximumReferences - initialWork;
	uint64_t			 remainingOutput = 512u * 1024u * 1024u;
	uint64_t			 remainingImageWork = 512u * 1024u * 1024u;
	idList<idStr>		 names;
	idList<bool>			  opaqueOccluders;
	worldTriangleTrace_t	  worldTriangles;
	idList<idStr>		 implicitKeys;
	idList<const char *> bindings;
	idList<idStr>		 owned;
	idList<int>			 used;
	idList<int>			 surfaceKeys;
	idList<sceneAlphaProof_t> vertexAlphaProof;
	idList<mapFog_t>	 fogs;
	idList<sunLight_t>	 suns;
	idList<surfaceEmission_t> emissions;
	idList<surfaceEmission_t> skyEmissions;
	bool					  hasSkyEmission = false;
	idList<mapSurfaceLight_t> surfaceLights;
	idList<surfaceOffsetOverride_t> surfaceOffsets;
	int								areaLimitedSetbacks	  = 0;
	int								setbackSurfaceCount	  = 0;
	int								wallAimedSurfaceCount = 0;
	if ( emitSurfaces && !skipProvisionalRamps &&
		 !ReadSurfaceOffsetOverrides( sourceBsp, bsp, bytes, surfaceOffsets ) ) {
		common->Warning( "jkxQ3Convert: invalid surface offset overrides for %s", sourceBsp );
		return;
	}
	int						   curvedSurfaceCount = 0;
	int						  maskedSurfaceCount = 0;
	idList<surfaceMaskImage_t> surfaceMasks;
	uint64_t				   surfaceMaskBytes = 0;
	bool					   kejimGlow		= false;
	if ( emitSurfaces && sourceBsp != NULL && outputNamespace.Assets( "lights" ) == "lights/jk2/" ) {
		idStr level;
		idStr( sourceBsp ).ExtractFileBase( level );
		if ( level.Icmp( "kejim_post" ) == 0 || level.Icmp( "kejim_base" ) == 0 ) {
			char hash[ 65 ];
			HashSourceBytes( bytes, bsp.FileBytes( ), hash );
			kejimGlow = strcmp( hash, "7758dd300182c96fc99bba3aa65ef2fba48daacf77d10a66af3c98429725fa48" ) == 0 ||
						strcmp( hash, "fc08f6e381a374b6df84a6613392b93b5c944dafb75accce9b0d09fd5a023ee6" ) == 0;
		}
	}
	idList<surfaceRectangleMask_t> rectangleMasks;
	int							   rectangleLightCount = 0;
	campaignRunners_t		  campaign;
	if ( emitSurfaces ) {
		emissions.SetNum( shaderCount );
		if ( refreshMap == NULL ) {
			skyEmissions.SetNum( shaderCount );
		}
	}
	names.SetNum( shaderCount );
	if ( trimWorldTriangles ) {
		opaqueOccluders.SetNum( shaderCount );
	}
	implicitKeys.SetNum( shaderCount );
	bindings.SetNum( shaderCount );
	used.SetNum( shaderCount );
	surfaceKeys.SetNum( shaderCount );
	for ( int i = 0; i < shaderCount; ++i ) {
		if ( trimWorldTriangles ) {
			opaqueOccluders[ i ] = false;
		}
		used[ i ]	  = 0;
		bindings[ i ] = NULL;
		bspShader_t shader;
		bsp.ReadShader( i, shader );
		surfaceKeys[ i ] = NativeSurfaceKey( NativeRavenSurface( shader.surfaceFlags ) );
	}
	for ( int i = 0; i < model.surfaceCount; ++i ) {
		bspSurface_t surface;
		bspShader_t	 shader;
		if ( !bsp.ReadSurface( model.firstSurface + i, surface ) || !bsp.ReadShader( surface.shader, shader ) ) {
			common->Warning( "jkxQ3Convert: invalid source material reference" );
			return;
		}
		if ( surface.type != MST_FLARE && surface.fog >= 0 ) {
			bspFog_t fog;
			if ( !bsp.ReadFog( surface.fog, fog ) ||
				 ( fog.brush != -1 &&
				   ( fog.brush < model.firstBrush || fog.brush - model.firstBrush >= model.brushCount ) ) ) {
				common->Warning( "jkxQ3Convert: source surface %d references fog outside the selected model",
								 model.firstSurface + i );
				return;
			}
		}
		if ( surface.type != MST_FLARE && ( shader.surfaceFlags & raven::SURF_NODRAW ) == 0 &&
			 ( surface.type == MST_PATCH || surface.indexCount > 0 ) ) {
			used[ surface.shader ] = ( shader.contents & raven::CONTENTS_FOG ) != 0 ? 2 : 1;
		}
	}
	if ( refreshRamp != NULL ) {
		const int rampSurfaces[] = { 13414, 13420 };
		for ( int i = 0; i < 2; ++i ) {
			bspSurface_t surface;
			bspShader_t	 shader;
			if ( !bsp.ReadSurface( rampSurfaces[ i ], surface ) || !bsp.ReadShader( surface.shader, shader ) ||
				 strcmp( shader.name, "textures/impdetention/light_white" ) != 0 ||
				 ( shader.surfaceFlags & raven::SURF_NODRAW ) != 0 || ( shader.contents & raven::CONTENTS_FOG ) != 0 ) {
				common->Warning( "jkxQ3Convert: unverified Kejim exit ramp surface material" );
				return;
			}
			used[ surface.shader ] = 1;
		}
	}
	bool	 success	 = true;
	int		 generated	 = 0;
	uint64_t nameStorage = 0;
	uint64_t keyStorage	 = 0;
	{
		assetSet_t assets;
		if ( !OpenSources( retailBase, assets, limits ) ) {
			return;
		}
		if ( emitRunners ) {
			campaign.playerDefinition = playerDefinition;
			if ( assets.MemoryBytes( ) >= limits.memoryLimit ||
				 !PrepareCampaignRunners( bsp, assets,
										  limits.memoryLimit - assets.MemoryBytes( ) + uint64_t( bsp.FileBytes( ) ),
										  remainingWork, stem, baseExitStem, campaign ) ) {
				common->Warning( "jkxQ3Convert: JK2 script runner preparation exceeded its input or resource limits" );
				return;
			}
			for ( int i = 0; i < campaign.entries.Num( ); ++i ) {
				const int usableModel = campaign.entries[ i ].usableModel;
				if ( usableModel == 0 ) {
					continue;
				}
				bspModel_t usable;
				if ( !bsp.ReadModel( usableModel, usable ) || uint64_t( usable.surfaceCount ) > remainingWork ) {
					common->Warning( "jkxQ3Convert: usable model material inventory exceeded its limits" );
					return;
				}
				remainingWork -= uint64_t( usable.surfaceCount );
				for ( int surfaceIndex = 0; surfaceIndex < usable.surfaceCount; ++surfaceIndex ) {
					bspSurface_t surface;
					bspShader_t	 shader;
					if ( !bsp.ReadSurface( usable.firstSurface + surfaceIndex, surface ) ||
						 !bsp.ReadShader( surface.shader, shader ) ) {
						return;
					}
					if ( surface.type != MST_FLARE && ( shader.surfaceFlags & raven::SURF_NODRAW ) == 0 &&
						 ( surface.type == MST_PATCH || surface.indexCount > 0 ) ) {
						used[ surface.shader ] = ( shader.contents & raven::CONTENTS_FOG ) != 0 ? 2 : 1;
					}
				}
			}
		}
		if ( refreshMap == NULL && !VerifySceneVertexAlpha( bsp, used, remainingWork, vertexAlphaProof ) ) {
			common->Warning( "jkxQ3Convert: scene vertex-alpha proof exceeds its input or work budget" );
			return;
		}
		librarySettings_t librarySettings;
		librarySettings.shaders.limits					 = limits;
		librarySettings.shaders.limits.maximumReferences = remainingWork;
		shaderLibrary_t library;
		if ( !library.Open( assets, librarySettings ) ) {
			common->Warning( "jkxQ3Convert: scene shader library failed (%d, %s, line %d)",
							 int( library.Diagnostic( ).error ), library.Diagnostic( ).source.name,
							 library.Diagnostic( ).shader.line );
			return;
		}
		idList<int> exported;
		remainingWork -= library.Diagnostic( ).references;
		if ( uint64_t( library.Count( ) ) > remainingWork ) {
			common->Warning( "jkxQ3Convert: scene export table exceeds remaining work budget" );
			return;
		}
		remainingWork -= uint64_t( library.Count( ) );
		const uint64_t exportTableBudget = uint64_t( library.Count( ) + 16 ) * sizeof( int );
		if ( baseHeld + assets.MemoryBytes( ) + library.MemoryBytes( ) + exportTableBudget >=
			 bspSettings_t( ).memoryLimit ) {
			common->Warning( "jkxQ3Convert: scene shader tables exhaust working memory" );
			return;
		}
		materialSettings_t fogSettings;
		fogSettings.assumeZeroEntityTextureOffset = true;
		fogSettings.limits.memoryLimit -=
			size_t( baseHeld + assets.MemoryBytes( ) + library.MemoryBytes( ) + exportTableBudget );
		if ( refreshMap == NULL && !PrepareFogs( bsp, model, library, remainingWork, fogs ) ) {
			return;
		}
		exported.SetNum( library.Count( ) );
		shaderView_t		  implicitSource;
		idList<unsigned char> implicitBytes;
		for ( int i = 0; i < exported.Num( ); ++i ) {
			exported[ i ] = -1;
		}
		for ( int i = 0; i < shaderCount && success; ++i ) {
			if ( used[ i ] == 0 ) {
				continue;
			}
			bspShader_t shader;
			bsp.ReadShader( i, shader );
			const int				   selected	  = library.Find( shader.name );
			const libraryDefinition_t *definition = library.Definition( selected );
			const libraryFile_t		  *file		  = definition != NULL ? library.File( definition->file ) : NULL;
			if ( used[ i ] == 2 ) {
				if ( refreshMap == NULL ) {
					bool bound = false;
					for ( int fog = 0; fog < fogs.Num( ) && remainingWork != 0; ++fog ) {
						--remainingWork;
						bspFog_t source;
						if ( bsp.ReadFog( fogs[ fog ].sourceFog, source ) &&
							 idStr::Icmp( shader.name, source.shader ) == 0 ) {
							bound = true;
							break;
						}
					}
					if ( !bound ) {
						common->Warning( "jkxQ3Convert: fog boundary '%s' has no bound native volume", shader.name );
						success = false;
						break;
					}
				}
				const shaderRecord_t *record = file != NULL ? file->view.Shader( definition->shader ) : NULL;
				if ( record == NULL || record->stageCount == 0 ) {
					continue;
				}
				used[ i ] = 1;
			}
			if ( refreshMap == NULL && modelIndex == 0 && file != NULL &&
				 ( shader.surfaceFlags & raven::SURF_SKY ) != 0 &&
				 !CollectSunLights( file->view, definition->shader, model, shader.name, remainingWork, suns ) ) {
				success = false;
				break;
			}
			if ( emitSurfaces && file != NULL ) {
				if ( ( shader.surfaceFlags & raven::SURF_SKY ) != 0 ) {
					if ( skyEmissions.Num( ) != 0 ) {
						if ( !ReadSurfaceEmission( assets, file->view, definition->shader, shader.name, fogSettings,
												   remainingWork, remainingImageWork, skyEmissions[ i ] ) ) {
							common->Warning( "jkxQ3Convert: invalid or unavailable sky surface emission for '%s'",
											 shader.name );
							success = false;
							break;
						}
						hasSkyEmission |= skyEmissions[ i ].intensity > 0;
					}
				} else if ( !ReadSurfaceEmission( assets, file->view, definition->shader, shader.name, fogSettings,
												  remainingWork, remainingImageWork, emissions[ i ] ) ) {
					common->Warning( "jkxQ3Convert: invalid or unavailable surface emission for '%s'", shader.name );
					success = false;
					break;
				}
			}
			if ( refreshMap != NULL ) {
				if ( trimWorldTriangles &&
					 !ClassifyTriangleOccluder( shader, library, fogSettings, remainingWork, opaqueOccluders[ i ] ) ) {
					success = false;
					break;
				}
				continue;
			}
			if ( definition == NULL ) {
				char key[ 512 ];
				if ( ( shader.surfaceFlags & raven::SURF_SKY ) != 0 || !archiveView_t::Normalize( shader.name, key ) ) {
					common->Warning( "jkxQ3Convert: unsupported implicit sky or invalid material name '%s'",
									 shader.name );
					success = false;
					break;
				}
				implicitKeys[ i ] = key;
				keyStorage += uint64_t( implicitKeys[ i ].Allocated( ) );
				for ( int j = 0; j < i; ++j ) {
					if ( remainingWork == 0 ) {
						success = false;
						break;
					}
					--remainingWork;
					if ( implicitKeys[ j ] == implicitKeys[ i ] && surfaceKeys[ j ] == surfaceKeys[ i ] ) {
						names[ i ] = names[ j ];
						if ( trimWorldTriangles ) {
							opaqueOccluders[ i ] = opaqueOccluders[ j ];
						}
						nameStorage += uint64_t( names[ i ].Allocated( ) );
						break;
					}
				}
				if ( !success ) {
					common->Warning( "jkxQ3Convert: implicit material alias lookup exceeded work budget" );
					break;
				}
				if ( !names[ i ].IsEmpty( ) ) {
					continue;
				}
			}
			const bool boundWorldMirror = definition != NULL && IsPortalShader( file->view, definition->shader );
			if ( boundWorldMirror &&
				 ( modelIndex != 0 ||
				   !BindWorldMirror( bsp, model, i,
									 baseHeld + exportTableBudget + assets.MemoryBytes( ) + library.MemoryBytes( ) +
										 PathMemory( owned ) + nameStorage + keyStorage,
									 remainingWork ) ) ) {
				common->Warning( "jkxQ3Convert: portal shader '%s' requires a coplanar world mirror with one "
								 "untargeted source portal",
								 shader.name );
				success = false;
				break;
			}
			if ( definition != NULL && !boundWorldMirror && exported[ selected ] >= 0 &&
				 surfaceKeys[ exported[ selected ] ] == surfaceKeys[ i ] &&
				 vertexAlphaProof[ exported[ selected ] ] == vertexAlphaProof[ i ] ) {
				names[ i ] = names[ exported[ selected ] ];
				if ( trimWorldTriangles ) {
					opaqueOccluders[ i ] = opaqueOccluders[ exported[ selected ] ];
				}
				nameStorage += uint64_t( names[ i ].Allocated( ) );
				continue;
			}
			const uint64_t		 selectedMemory =
				file != NULL ? file->view.MemoryBytes( ) + uint64_t( file->bytes.NumAllocated( ) ) : 0;
			const uint64_t		 other = baseHeld + exportTableBudget + PathMemory( owned ) + nameStorage + keyStorage +
										 library.MemoryBytes( ) - selectedMemory;
			const idStr			 materialStem = idStr( stem ) + va( "_m%d", i );
			success							  = ExportMaterial(
				assets, file != NULL ? file->view : implicitSource, file != NULL ? file->bytes : implicitBytes,
				definition != NULL ? definition->shader : -1, other, materialStem, names[ i ], owned, remainingWork,
				remainingOutput, remainingImageWork, definition == NULL ? shader.name : NULL, &shader, false,
				trimWorldTriangles ? &opaqueOccluders[ i ] : NULL, false, vertexAlphaProof[ i ] == SCENE_ALPHA_OPAQUE,
				boundWorldMirror );
			if ( success ) {
				nameStorage += uint64_t( names[ i ].Allocated( ) );
				if ( selected >= 0 ) {
					exported[ selected ] = i;
				}
				++generated;
				common->Printf( "jkxQ3Convert: scene shader %d '%s' -> %s\n", i, shader.name, names[ i ].c_str( ) );
			} else {
				common->Warning( "jkxQ3Convert: scene shader %d '%s' could not be exported from '%s'", i, shader.name,
								 file != NULL ? file->source.name : shader.name );
			}
		}
		for ( int i = 0; i < campaign.sounds.Num( ) && success; ++i ) {
			const icarusSoundEntry_t &sound = campaign.sounds[ i ];
			const uint64_t			  held	= assets.MemoryBytes( ) + library.MemoryBytes( ) + exportTableBudget +
											  PathMemory( owned ) + nameStorage + keyStorage;
			success = held < limits.memoryLimit &&
					  ExportResolvedSound( assets, sound.reference, sound.path, limits.memoryLimit - held,
										   &remainingOutput, &remainingWork );
			if ( success ) {
				owned.Append( sound.path );
				if ( sound.mode != ICARUS_SOUND_DEFAULT || sound.music || sound.looping ) {
					idStr shader;
					success = ExportIcarusSoundShader( sound.path, shader, remainingOutput, sound.music,
													   sound.mode == ICARUS_SOUND_GLOBAL, sound.looping );
					if ( success ) {
						owned.Append( shader );
					}
				}
			}
		}
		if ( success && emitRunners && sourceBsp != NULL ) {
			success = ExportJK2SceneCaptions( assets, sourceBsp, stem, campaign.sounds, owned );
		}
		if ( success && emitRunners ) {
			success =
				ExportLocalAmbience( bsp, assets, stem, campaign.ambienceEntities, remainingOutput, remainingWork,
									 owned ) &&
				ExportPlacedModels( retailBase, stem, assets, campaign,
									baseHeld + exportTableBudget + nameStorage + keyStorage + library.MemoryBytes( ),
									remainingWork, remainingOutput, owned );
		}
		if ( success && emitSurfaces ) {
			for ( int i = 0; i < shaderCount && success; ++i ) {
				if ( used[ i ] != 1 ) {
					continue;
				}
				bspShader_t shader;
				bsp.ReadShader( i, shader );
				const emissionMaskSettings_t *profile = FindEmissionMaskSettings( shader.name );
				surfaceEmission_t			 &emission = emissions[ i ];
				if ( profile == NULL ||
					 ( emission.intensity <= 0 && ( !kejimGlow || profile->supplementalIntensity <= 0 ) ) ) {
					continue;
				}
				if ( emission.intensity <= 0 ) {
					emission.intensity		  = profile->supplementalIntensity;
					emission.supplementalGlow = true;
					emission.detail			  = profile->surfaceDetail;
				}
				if ( skipProvisionalRamps ) {
					continue;
				}
				surfaceMaskImage_t &mask = surfaceMasks.Alloc( );
				mask.shader				 = i;
				mask.stripFalloff		 = profile->stripFalloff;
				assetReference_t   reference;
				idList<byte>	   encoded;
				uint64_t		   peak = 0;
				materialSettings_t settings;
				settings.limits		= limits;
				const uint64_t held = assets.MemoryBytes( ) + baseHeld + PathMemory( owned ) + exportTableBudget +
									  nameStorage + keyStorage + library.MemoryBytes( ) + surfaceMaskBytes;
				success =
					held < limits.memoryLimit && assets.Image( profile->sourceImage, reference ) &&
					ReadSourcePixels( assets, reference, limits.memoryLimit - held, encoded, mask.pixels, mask.width,
									  mask.height, remainingWork, peak, remainingImageWork, settings );
				if ( success && held + encoded.NumAllocated( ) < limits.memoryLimit ) {
					settings.limits.memoryLimit -= size_t( held + encoded.NumAllocated( ) );
					idVec3 tint;
					success =
						GenerateEmissionMask( mask.pixels, mask.width, mask.height, *profile, settings.limits,
											  remainingImageWork, profile->usePeakChannel ? tint.ToFloatPtr( ) : NULL );
					if ( success && profile->usePeakChannel ) {
						const float peakColor = Max( emission.color.x, Max( emission.color.y, emission.color.z ) );
						emission.color		  = tint * peakColor;
					}
					surfaceMaskBytes += mask.pixels.NumAllocated( );
				} else {
					success = false;
				}
				if ( !success ) {
					common->Warning( "jkxQ3Convert: cannot load source emission mask for %s", shader.name );
				}
			}
		}
	}

	const int explicitSunCount = suns.Num( );
	for ( int index = 0; success && hasSkyEmission && index < model.surfaceCount; ++index ) {
		bspSurface_t surface;
		const int	 source = model.firstSurface + index;
		if ( remainingWork == 0 || !bsp.ReadSurface( source, surface ) ) {
			success = false;
			break;
		}
		--remainingWork;
		const surfaceEmission_t &emission = skyEmissions[ surface.shader ];
		if ( emission.intensity == 0 || surface.type == MST_FLARE ||
			 ( surface.type != MST_PATCH && surface.indexCount == 0 ) ) {
			continue;
		}
		bspShader_t shader;
		if ( !bsp.ReadShader( surface.shader, shader ) ) {
			success = false;
			break;
		}
		if ( ( shader.surfaceFlags & ( raven::SURF_SKY | raven::SURF_NODRAW ) ) != raven::SURF_SKY ) {
			continue;
		}
		geometrySettings_t geometry;
		const uint64_t	   held =
			baseHeld + PathMemory( owned ) + nameStorage + keyStorage + projectorAreas.StorageBytes( );
		if ( held >= geometry.limits.memoryLimit ) {
			success = false;
			break;
		}
		geometry.limits.memoryLimit -= size_t( held - uint64_t( bsp.FileBytes( ) ) );
		geometry.limits.maximumReferences = remainingWork;
		surfaceMesh_t		 mesh;
		geometryDiagnostic_t diagnostic;
		sunLight_t			 fill;
		if ( !DecodeSurface( bsp, source, geometry, mesh, diagnostic ) ) {
			common->Warning( "jkxQ3Convert: cannot decode emitting sky surface %d", source );
			success = false;
			break;
		}
		remainingWork -= diagnostic.referencesProcessed;
		if ( !BuildSkySurfaceFill( mesh, model, emission.intensity, emission.color.ToFloatPtr( ), geometry.limits,
								   remainingWork, fill ) ) {
			common->Warning( "jkxQ3Convert: cannot build sky fill from surface %d", source );
			success = false;
			break;
		}
		const int skyFillCount = suns.Num( ) - explicitSunCount;
		if ( uint64_t( skyFillCount ) > remainingWork ) {
			success = false;
			break;
		}
		remainingWork -= uint64_t( skyFillCount );
		bool duplicate = false;
		for ( int previous = explicitSunCount; previous < suns.Num( ); ++previous ) {
			if ( SameSkySurfaceFill( suns[ previous ], fill ) ) {
				duplicate = true;
				break;
			}
		}
		if ( duplicate ) {
			continue;
		}
		if ( skyFillCount >= MAX_SCENE_SKY_FILLS ) {
			common->Warning( "jkxQ3Convert: unique authored sky fill count exceeds %d", MAX_SCENE_SKY_FILLS );
			success = false;
			break;
		}
		suns.Append( fill );
	}
	skyEmissions.Clear( );
	if ( success && suns.Num( ) > explicitSunCount ) {
		common->Printf( "jkxQ3Convert: generated %d authored sky fills (in addition to %d suns)\n",
						suns.Num( ) - explicitSunCount, explicitSunCount );
	}
	const worldTriangleTrace_t *triangleTrace = NULL;
	uint64_t					staticModelBytes = 0;
	if ( success && trimWorldTriangles ) {
		geometrySettings_t geometry;
		const uint64_t	   held =
			baseHeld + PathMemory( owned ) + nameStorage + keyStorage + projectorAreas.StorageBytes( );
		if ( held >= geometry.limits.memoryLimit ) {
			success = false;
		} else {
			geometry.limits.memoryLimit -= size_t( held - uint64_t( bsp.FileBytes( ) ) );
			geometry.limits.maximumReferences = remainingWork;
			idList<staticOccluderTriangle_t> native;
			if ( staticOccluderMap != NULL ) {
				success = CollectNativeStaticOccluders( *staticOccluderMap, geometry.limits, remainingWork, native,
														staticModelBytes );
				const uint64_t nativeBytes =
					staticModelBytes + uint64_t( native.NumAllocated( ) ) * sizeof( staticOccluderTriangle_t );
				success = success && nativeBytes < geometry.limits.memoryLimit;
				if ( success ) {
					geometry.limits.memoryLimit -= size_t( nativeBytes );
					common->Printf( "jkxQ3Convert: collected %d opaque native static triangles\n", native.Num( ) );
				}
			}
			success = success && worldTriangles.Build( bsp, opaqueOccluders.Ptr( ), opaqueOccluders.Num( ), geometry,
													   remainingWork, staticOccluderMap != NULL ? &native : NULL );
		}
		if ( success ) {
			triangleTrace = &worldTriangles;
			const char *traceRole = spotTrim != NULL || projectorProc != NULL
										? ( pointTrim != NULL ? "point/projector" : "projector" )
										: "point";
			common->Printf( "jkxQ3Convert: %s occlusion indexed %d opaque world triangles (%llu bytes)\n", traceRole,
							worldTriangles.TriangleCount( ),
							static_cast<unsigned long long>( worldTriangles.MemoryBytes( ) ) );
		} else {
			common->Warning( "jkxQ3Convert: could not index world triangles within geometry, work or memory limits" );
		}
	}
	int						 boundSurfaceCount = 0;
	const mapScriptRunner_t *exitRamp		   = refreshRamp;
	if ( success && emitSurfaces && exitRamp == NULL ) {
		for ( int i = 0; i < campaign.entries.Num( ); ++i ) {
			const mapScriptRunner_t &entry = campaign.entries[ i ];
			if ( entry.sourceEntity == 296 && entry.usableModel == 125 && entry.scriptedMover &&
				 strcmp( entry.scriptTargetName, "exit_ramp" ) == 0 ) {
				exitRamp = &entry;
				break;
			}
		}
	}
	const int ownerCount = refreshMap != NULL ? int( exitRamp != NULL ) : campaign.entries.Num( );
	for ( int pass = 0; success && emitSurfaces && pass <= ownerCount; ++pass ) {
		const bool				 bound = pass != 0;
		const mapScriptRunner_t *owner =
			!bound ? NULL : ( refreshMap != NULL ? exitRamp : &campaign.entries[ pass - 1 ] );
		if ( bound && ( owner == NULL || !IsInlineSurfaceEmitter( *owner ) ) ) {
			continue;
		}
		const bool legacyRamp	= bound && owner == exitRamp;
		bspModel_t emitterModel = model;
		if ( bound &&
			 ( !bsp.ReadModel( owner->usableModel, emitterModel ) ||
			   ( legacyRamp && ( emitterModel.firstSurface != 13409 || emitterModel.surfaceCount != 18 ) ) ) ) {
			common->Warning( "jkxQ3Convert: unverified inline emitter owner %d", owner->sourceEntity );
			success = false;
			break;
		}
		for ( int i = 0; i < emitterModel.surfaceCount && success; ++i ) {
			bspSurface_t surface;
			if ( remainingWork == 0 || !bsp.ReadSurface( emitterModel.firstSurface + i, surface ) ) {
				success = false;
				break;
			}
			--remainingWork;
			const surfaceEmission_t &emission = emissions[ surface.shader ];
			if ( surface.type == MST_FLARE || used[ surface.shader ] != 1 || emission.intensity == 0 ||
				 ( bound && emission.supplementalGlow ) ) {
				continue;
			}
			bspShader_t emitterShader;
			if ( !bsp.ReadShader( surface.shader, emitterShader ) ) {
				success = false;
				break;
			}
			if ( ( emitterShader.surfaceFlags & raven::SURF_NODRAW ) != 0 ||
				 ( surface.type != MST_PATCH && surface.indexCount == 0 ) ) {
				continue;
			}
			const uint64_t held = baseHeld + PathMemory( owned ) + nameStorage + keyStorage +
								  projectorAreas.StorageBytes( ) + worldTriangles.MemoryBytes( ) + staticModelBytes +
								  surfaceMaskBytes;
			geometrySettings_t geometry;
			if ( held >= geometry.limits.memoryLimit || surfaceLights.Num( ) >= MAX_SURFACE_LIGHTS ) {
				common->Warning( "jkxQ3Convert: surface emitter memory or count limit exceeded" );
				success = false;
				break;
			}
			geometry.limits.memoryLimit -= size_t( held - uint64_t( bsp.FileBytes( ) ) );
			geometry.limits.maximumReferences = remainingWork;
			surfaceMesh_t		 mesh;
			geometryDiagnostic_t diagnostic;
			if ( !DecodeSurface( bsp, emitterModel.firstSurface + i, geometry, mesh, diagnostic ) ) {
				common->Warning( "jkxQ3Convert: cannot decode emitting surface %d", emitterModel.firstSurface + i );
				success = false;
				break;
			}
			remainingWork -= diagnostic.referencesProcessed;
			const uint64_t footprintWork = uint64_t( mesh.indices.Num( ) ) * 2;
			if ( footprintWork > remainingWork ) {
				success = false;
				break;
			}
			remainingWork -= footprintWork;
			mapSurfaceLight_t light;
			if ( !BuildSurfaceLight( mesh, emission, light ) ) {
				common->Warning( "jkxQ3Convert: cannot fit emitting surface %d", mesh.sourceSurface );
				success = false;
				break;
			}
			light.supplementalGlow				  = emission.supplementalGlow;
			light.surfaceDetail					  = emission.detail;
			const surfaceLightSettings_t &profile = FindSurfaceLightSettings( emitterShader.name );
			light.fixtureFlare		  = !bound && profile.flare.materialSuffix != NULL ? &profile.flare : NULL;
			const uint64_t indexCount = mesh.indices.Num( );
			const uint64_t footprintFitWork =
				mesh.source.type == MST_PLANAR && indexCount <= 96 ? indexCount * indexCount : 0;
			if ( footprintFitWork > remainingWork ) {
				common->Warning( "jkxQ3Convert: surface-light footprint fitting exceeds the work budget" );
				success = false;
				break;
			}
			remainingWork -= footprintFitWork;
			FitSurfaceLightFootprint( mesh, light );
			const bool			curved = NeedsCurvedProjection( mesh, light );
			surfaceMaskImage_t *mask   = NULL;
			for ( int j = 0; j < surfaceMasks.Num( ); ++j ) {
				if ( surfaceMasks[ j ].shader == surface.shader ) {
					mask = &surfaceMasks[ j ];
					break;
				}
			}
			idList<byte> curvedMask;
			if ( curved ) {
				if ( !FitCurvedSurfaceProjector( mesh, geometry.patchSubdivisions, light ) ||
					 ( !skipProvisionalRamps && !RasterizeCurvedSurfaceMask( mesh, light, mask, geometry.limits,
																			 remainingImageWork, curvedMask ) ) ) {
					common->Warning( "jkxQ3Convert: curved emission projection failed for surface %d",
									 mesh.sourceSurface );
					success = false;
					break;
				}
				++curvedSurfaceCount;
				if ( mask != NULL ) {
					++mask->projectors;
				}
			}
			if ( light.fixtureFlare != NULL ) {
				if ( !FindFixtureRecess( bsp, emitterModel, mesh, geometry.limits, remainingWork, light ) ) {
					common->Warning( "jkxQ3Convert: housing detection failed for surface %d", mesh.sourceSurface );
					success = false;
					break;
				}
			}
			// Trace from the exposed aperture so a recessed fixture cannot
			// mistake its own lip for the far receiver.
			if ( !ClearSurfaceLightHousing( light ) ) {
				common->Warning( "jkxQ3Convert: invalid source housing clearance for surface %d", mesh.sourceSurface );
				success = false;
				break;
			}
			if ( bound ) {
				if ( ( legacyRamp && ( ( mesh.sourceSurface != 13414 && mesh.sourceSurface != 13420 ) ||
									   strcmp( emitterShader.name, "textures/impdetention/light_white" ) != 0 ) ) ||
					 !PlaceBoundSurfaceLight( light, owner->sourceEntity, owner->origin ) ) {
					common->Warning( "jkxQ3Convert: unverified bound surface emitter %d on owner %d",
									 mesh.sourceSurface, owner->sourceEntity );
					success = false;
					break;
				}
				light.scopedToOwner = !legacyRamp;
				if ( legacyRamp ) {
					++boundSurfaceCount;
				}
			}
			projectorTrim_t trim;
			if ( !bound && spotTrim != NULL ) {
				lightRaySettings_t sampling = *spotTrim;
				if ( light.supplementalGlow ) {
					// Long tiled strips still use the same depth fitter. Bound their initial
					// sampling grid so its adaptive second pass can refine within the ray budget.
					const lightProjector_t &spot = light.projector;
					const idVec3			right( spot.right[ 0 ], spot.right[ 1 ], spot.right[ 2 ] );
					const idVec3			up( spot.up[ 0 ], spot.up[ 1 ], spot.up[ 2 ] );
					const double			expansion =
						Max( double( spot.nearDepth ), light.apexOffset + sampling.referenceDepth ) / spot.targetDepth;
					sampling.spacing =
						Max( sampling.spacing, 2.0 * Max( right.Length( ), up.Length( ) ) * expansion / 64.0 );
				}
				if ( !TrimProjectorDepth( bsp, model, sampling, geometry.limits, remainingWork, light.projector, trim,
										  triangleTrace, mesh.sourceSurface, light.apexOffset, curved ) ) {
					common->Warning( "jkxQ3Convert: surface trim trace failed for surface %d (%s, %llu work remaining)",
									 mesh.sourceSurface, emitterShader.name,
									 static_cast<unsigned long long>( remainingWork ) );
					success = false;
					break;
				}
			}
			if ( !curved && !bound && projectorProc != NULL ) {
				lightProjector_t fitted = light.projector;
				bool trimmed;
				if ( !FitProjectorAreaSides( projectorAreas, geometry.limits, remainingWork, fitted, trimmed, &bsp,
											 &model, triangleTrace, mesh.sourceSurface, trim.trimmed ) ) {
					common->Warning( "jkxQ3Convert: native area side fitting failed for surface %d",
									 mesh.sourceSurface );
					success = false;
					break;
				}
				if ( trimmed && FindEmissionMaskSettings( emitterShader.name ) != NULL ) {
					const uint64_t apertureWork = 2 * uint64_t( mesh.vertices.Num( ) );
					if ( apertureWork > remainingWork ) {
						common->Warning( "jkxQ3Convert: surface aperture check exceeds the work budget" );
						success = false;
						break;
					}
					remainingWork -= apertureWork;
					trimmed = PreservesSurfaceAperture( mesh, light.projector, fitted );
				}
				if ( trimmed ) {
					light.projector = fitted;
					++areaTrimmedSurfaces;
				}
			}
			// Apply the spread after the geometric trim so the fitted cap depths
			// and fixture opening match the original projection.
			if ( !curved && !WidenSurfaceLightProjector( light, profile.projectorSpreadDegrees ) ) {
				common->Warning( "jkxQ3Convert: invalid projector spread for surface %d", mesh.sourceSurface );
				success = false;
				break;
			}
			if ( !ClearSurfaceLightHousing( light ) ) {
				common->Warning( "jkxQ3Convert: housing clearance exceeds projector for surface %d",
								 mesh.sourceSurface );
				success = false;
				break;
			}
			float offset   = profile.sourceOffset;
			bool  wallWash = false;
			for ( int j = 0; j < surfaceOffsets.Num( ); ++j ) {
				surfaceOffsetOverride_t &override = surfaceOffsets[ j ];
				if ( override.surface == mesh.sourceSurface ) {
					offset			 = override.distance;
					wallWash		 = override.wallWash;
					override.applied = true;
					break;
				}
			}
			float padding = 0;
			if ( offset > 0 ) {
				float aim[ 3 ] = { };
				if ( wallWash && profile.wallAimSlope > 0 && !bound &&
					 !AimSurfaceLightAtAdjacentWall( light, profile, bsp, model, triangleTrace, geometry.limits,
													 remainingWork, aim, padding ) ) {
					success = false;
					break;
				}
				if ( padding > 0 ) {
					RestoreWallWashAperture( light );
				}
				float	   applied = offset;
				const bool fitted  = !bound && projectorProc != NULL
										 ? FitSurfaceLightSourceOffset( light, offset, aim, padding, projectorAreas,
																		geometry.limits, remainingWork, applied )
										 : SetSurfaceLightSourceOffset( light, offset, aim, padding );
				if ( !fitted ) {
					common->Warning( "jkxQ3Convert: invalid source offset for surface %d", mesh.sourceSurface );
					success = false;
					break;
				}
				if ( applied < offset ) {
					++areaLimitedSetbacks;
					common->Printf( "jkxQ3Convert: surface %d source offset limited from %.1f to %.1f units\n",
									mesh.sourceSurface, double( offset ), double( applied ) );
				}
				if ( applied == 0 ) {
					padding = 0;
				}
				if ( padding > 0 ) {
					for ( int axis = 0; axis < 3; ++axis ) {
						light.color[ axis ] *= profile.wallBrightnessScale;
					}
				}
				++setbackSurfaceCount;
				wallAimedSurfaceCount += padding > 0;
			}
			int						  fadeAxis		   = -1;
			float					  maskUV[ 2 ][ 3 ] = { };
			if ( !curved && mask != NULL ) {
				if ( !SurfaceMaskUV( mesh, light, maskUV ) ) {
					// A single projector cannot reproduce non-affine source UVs.
					// Keep the authored visual glow on these supplemental fixtures.
					if ( emission.supplementalGlow ) {
						++mask->nonAffineFaces;
						continue;
					}
					common->Warning( "jkxQ3Convert: no planar emission mask UVs for surface %d (%s)",
									 mesh.sourceSurface, emitterShader.name );
					success = false;
					break;
				}
				if ( padding > 0 ) {
					// A wall-wash reaches outside the housing across the row.
					// Preserve its long-axis repeats and extend the central strip
					// across the padded width, without repeating the short axis.
					const idVec3 right( light.flareRight[ 0 ], light.flareRight[ 1 ], light.flareRight[ 2 ] );
					const idVec3 up( light.flareUp[ 0 ], light.flareUp[ 1 ], light.flareUp[ 2 ] );
					fadeAxis				  = right.LengthSqr( ) < up.LengthSqr( ) ? 0 : 1;
					const float stripPosition = ChooseSurfaceMaskStrip( *mask, maskUV, fadeAxis );
					for ( int axis = 0; axis < 2; ++axis ) {
						maskUV[ axis ][ 2 ] += stripPosition * maskUV[ axis ][ fadeAxis ];
						maskUV[ axis ][ fadeAxis ] = 0;
					}
				}
				++mask->projectors;
				++maskedSurfaceCount;
			}
			const surfaceRectangleMask_t *rectangle = NULL;
			if ( !curved && !skipProvisionalRamps &&
				 ( idStr::Icmp( emitterShader.name, "textures/kejim/flatwhite" ) == 0 ||
				   idStr::Icmp( emitterShader.name, "textures/kejim/flatwhite_half" ) == 0 ||
				   idStr::Icmp( emitterShader.name, "textures/kejim/flatblue" ) == 0 ) ) {
				rectangle = FindSurfaceRectangleMask( light, rectangleMasks, geometry.limits, remainingImageWork );
				if ( rectangle == NULL ) {
					common->Warning( "jkxQ3Convert: invalid rectangle mask for surface %d", mesh.sourceSurface );
					success = false;
					break;
				}
				++rectangleLightCount;
			}
			if ( !skipProvisionalRamps && !ExportSurfaceRamps( stem, light, geometry.limits, owned, remainingOutput,
															   remainingImageWork, curved ? NULL : mask, maskUV,
															   fadeAxis, rectangle, curved ? &curvedMask : NULL ) ) {
				common->Warning( "jkxQ3Convert: surface attenuation output failed for surface %d", mesh.sourceSurface );
				success = false;
				break;
			}
			surfaceLights.Append( light );
		}
	}
	if ( success && exitRamp != NULL && boundSurfaceCount != 2 ) {
		common->Warning( "jkxQ3Convert: expected two bound Kejim exit ramp projectors, got %d", boundSurfaceCount );
		success = false;
	}
	for ( int i = 0; success && i < surfaceOffsets.Num( ); ++i ) {
		if ( !surfaceOffsets[ i ].applied ) {
			common->Warning( "jkxQ3Convert: surface offset refers to non-emitting surface %d",
							 surfaceOffsets[ i ].surface );
			success = false;
		}
	}
	if ( success && emitSurfaces ) {
		common->Printf( "jkxQ3Convert: set source offset on %d surface lights (%d aimed toward adjacent walls)\n",
						setbackSurfaceCount, wallAimedSurfaceCount );
	}
	if ( success && areaLimitedSetbacks > 0 ) {
		common->Printf( "jkxQ3Convert: area-limited source offsets on %d surface lights\n", areaLimitedSetbacks );
	}
	if ( success && rectangleLightCount > 0 ) {
		common->Printf( "jkxQ3Convert: %d flat-panel surface lights used %d rectangular masks\n", rectangleLightCount,
						rectangleMasks.Num( ) );
	}
	if ( success && curvedSurfaceCount > 0 ) {
		common->Printf( "jkxQ3Convert: exported %d curved surface light masks\n", curvedSurfaceCount );
	}
	if ( success && maskedSurfaceCount > 0 ) {
		common->Printf( "jkxQ3Convert: aligned emission masks to source UVs on %d surface lights\n",
						maskedSurfaceCount );
	}
	for ( int i = 0; success && i < surfaceMasks.Num( ); ++i ) {
		const surfaceMaskImage_t &mask = surfaceMasks[ i ];
		bspShader_t				  shader;
		bsp.ReadShader( mask.shader, shader );
		common->Printf( "jkxQ3Convert: %s emission mask on %d projectors%s\n", shader.name, mask.projectors,
						emissions[ mask.shader ].supplementalGlow ? " (supplemental)" : "" );
		if ( mask.nonAffineFaces > 0 ) {
			common->Printf( "jkxQ3Convert: %s retained visual glow on %d faces without affine UVs\n", shader.name,
							mask.nonAffineFaces );
		}
	}
	surfaceMasks.Clear( );
	emissions.Clear( );
	if ( refreshMap != NULL ) {
		const uint64_t held		   = uint64_t( bsp.FileBytes( ) ) + PathMemory( owned ) + staticMapBytes +
									 uint64_t( surfaceLights.NumAllocated( ) ) * sizeof( mapSurfaceLight_t );
		const size_t   memoryLimit = bspSettings_t( ).memoryLimit;
		if ( !success || held >= memoryLimit ||
			 !PublishSurfaceRefresh( stem, refreshInputBase, *refreshMap, surfaceLights, exitRamp, allowKejimRamp,
									 owned, memoryLimit - size_t( held ) ) ) {
			for ( int i = 0; i < owned.Num( ); ++i ) {
				fileSystem->RemoveFileChecked( owned[ i ] );
			}
			common->Warning(
				"jkxQ3Convert: surface-refresh failed; generated dependencies from this invocation removed" );
		} else if ( projectorProc != NULL ) {
			common->Printf( "jkxQ3Convert: native areas trimmed %d surface-light volumes\n", areaTrimmedSurfaces );
		}
		return;
	}
	if ( success ) {
		for ( int i = 0; i < shaderCount; ++i ) {
			bindings[ i ] = names[ i ].IsEmpty( ) ? NULL : names[ i ].c_str( );
		}
		idList<int> exportedUsables;
		for ( int i = 0; i < campaign.entries.Num( ) && success; ++i ) {
			const int usableModel = campaign.entries[ i ].usableModel;
			if ( usableModel == 0 || campaign.entries[ i ].placedModel[ 0 ] != '\0' ||
				 exportedUsables.FindIndex( usableModel ) >= 0 ) {
				continue;
			}
			if ( campaign.entries[ i ].collisionOnlyMover || campaign.entries[ i ].externalBrushClip ) {
				const idStr name	  = outputNamespace.Assets( "models" ) + stem + va( "_clip_b%d.lwo", usableModel );
				idStr		collision = name;
				collision.SetFileExtension( "cm" );
				idFile_Memory brush;
				mapSettings_t brushSettings;
				mapReport_t	  brushReport;
				if ( fileSystem->ReadFile( collision, NULL ) >= 0 ||
					 !WriteBrushCollisionEntity( bsp, usableModel, brush, brushSettings, brushReport ) ) {
					success = false;
					break;
				}
				Lexer lexer( LEXFL_NOFATALERRORS );
				lexer.LoadMemory( brush.GetDataPtr( ), brush.Length( ), name.c_str( ) );
				idMapEntity *entity = idMapEntity::Parse( lexer, false, CURRENT_MAP_VERSION, false );
				success =
					entity != NULL && collisionModelManager->WriteCollisionModelForMapEntity( entity, name, false );
				delete entity;
				if ( success ) {
					owned.Append( collision );
				}
				if ( !success || campaign.entries[ i ].collisionOnlyMover ) {
					exportedUsables.Append( usableModel );
					continue;
				}
			}
			const idStr output	= outputNamespace.Assets( "models" ) + stem + va( "_b%d.lwo", usableModel );
			const idStr pending = output + ".pending";
			if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
				common->Warning( "jkxQ3Convert: usable model output already exists: %s", output.c_str( ) );
				success = false;
				break;
			}
			lwoSettings_t  modelSettings;
			const uint64_t modelHeld = tableBudget + PathMemory( owned ) + nameStorage + keyStorage +
									   RUNNER_SCRATCH_BYTES + staticMapBytes + staticModelBytes +
									   worldTriangles.MemoryBytes( );
			if ( modelHeld >= modelSettings.geometry.limits.memoryLimit ) {
				success = false;
				break;
			}
			modelSettings.geometry.limits.memoryLimit -= size_t( modelHeld );
			modelSettings.geometry.limits.maximumReferences = remainingWork;
			modelSettings.materialNames						= bindings.Ptr( );
			modelSettings.materialNameCount					= shaderCount;
			if ( campaign.entries[ i ].consoleSymbolOverlay ) {
				modelSettings.requiredShaderNamePart = "_puzzle0";
			}
			modelSettings.outputLimit						= remainingOutput;
			lwoReport_t report;
			{
				idFileLocal file( fileSystem->OpenFileWrite( pending ) );
				success = static_cast<idFile *>( file ) != NULL &&
						  WriteLwoModel( bsp, usableModel, *static_cast<idFile *>( file ), modelSettings, report ) &&
						  file->Sync( );
			}
			if ( !success || !fileSystem->PromoteFile( pending, output ) ) {
				fileSystem->RemoveFileChecked( pending );
				common->Warning( "jkxQ3Convert: usable model export failed for BSP model %d (%d)", usableModel,
								 int( report.error ) );
				success = false;
				break;
			}
			remainingWork -= report.references;
			remainingOutput -= report.bytesWritten;
			owned.Append( output );
			exportedUsables.Append( usableModel );
		}
	}
	if ( success ) {
		const uint64_t held = tableBudget + PathMemory( owned ) + nameStorage + keyStorage +
							  uint64_t( fogs.NumAllocated( ) ) * sizeof( mapFog_t ) +
							  uint64_t( suns.NumAllocated( ) ) * sizeof( sunLight_t ) +
							  uint64_t( surfaceLights.NumAllocated( ) ) * sizeof( mapSurfaceLight_t ) + 262144 +
							  ( emitRunners ? RUNNER_SCRATCH_BYTES : 0 ) + projectorAreas.StorageBytes( ) +
							  worldTriangles.MemoryBytes( ) + staticMapBytes + staticModelBytes;
		if ( uint64_t( owned.Num( ) ) > remainingWork ) {
			success = false;
		} else {
			remainingWork -= uint64_t( owned.Num( ) );
			success = ExportMap( bsp, bytes, modelIndex, stem, true, bindings.Ptr( ), bindings.Num( ), held,
								 remainingWork, remainingOutput, fogs.Ptr( ), fogs.Num( ), suns.Ptr( ), suns.Num( ),
								 pointTrim, spotTrim, surfaceLights.Ptr( ), surfaceLights.Num( ), groupPoints,
								 emitRunners ? &campaign : NULL, projectorProc != NULL ? &projectorAreas : NULL,
								 projectorMapCRC, inlineWorld, bakeOnlyPoints, triangleTrace, skipProvisionalRamps );
		}
	}
	if ( !success ) {
		for ( int i = 0; i < owned.Num( ); ++i ) {
			fileSystem->RemoveFileChecked( owned[ i ] );
		}
		common->Warning( "jkxQ3Convert: lit scene failed; generated dependencies from this invocation removed" );
		return;
	}
	if ( projectorProc != NULL ) {
		common->Printf( "jkxQ3Convert: native areas trimmed %d surface-light volumes\n", areaTrimmedSurfaces );
	}
	common->Printf(
		"jkxQ3Convert: lit scene bound %d native materials; visibility, lighting quality and campaign remain "
		"unqualified\n",
		generated );
	if ( emitSurfaces ) {
		if ( skipProvisionalRamps ) {
			common->Printf( "jkxQ3Convert: skipped %d provisional surface ramp files; run surface-refresh before use\n",
							2 * surfaceLights.Num( ) );
		}
		common->Printf( "jkxQ3Convert: emitted %d world surface projectors\n",
						surfaceLights.Num( ) - boundSurfaceCount );
		if ( boundSurfaceCount != 0 ) {
			common->Printf( "jkxQ3Convert: emitted %d mover-bound surface projectors\n", boundSurfaceCount );
		}
	}
}

static void IcarusInfo( const char *base, const char *member ) {
	assetSet_t			  assets;
	assetReference_t	  reference;
	idList<unsigned char> bytes;
	if ( !OpenSources( base, assets ) || !assets.Find( member, reference ) ||
		 !assets.Read( reference, bytes, icarusView_t::MAX_BYTES ) ) {
		common->Warning( "jkxQ3Convert: cannot read ICARUS archive member '%s'", member );
		return;
	}
	icarusView_t script;
	if ( !script.Open( bytes.Ptr( ), bytes.Num( ) ) ) {
		common->Warning( "jkxQ3Convert: malformed ICARUS script '%s' (error %d at byte %d)", reference.name,
						 int( script.Error( ) ), script.ErrorOffset( ) );
		return;
	}
	common->Printf( "jkxQ3Convert: ICARUS '%s': %d blocks\n", reference.name, script.Count( ) );
	int					offset = icarusView_t::FIRST_INSTRUCTION;
	icarusInstruction_t instruction;
	while ( script.ReadInstruction( offset, instruction ) ) {
		const char *dependency = script.LiteralDependency( instruction );
		if ( dependency != NULL ) {
			char normalized[ 512 ];
			if ( archiveView_t::Normalize( dependency, normalized ) ) {
				common->Printf( "jkxQ3Convert: ICARUS dependency at byte %d: %s\n", offset, normalized );
			} else {
				common->Warning( "jkxQ3Convert: ICARUS dependency at byte %d is not a portable path", offset );
			}
		}
		offset = instruction.nextOffset;
	}
}

struct icarusPath_t {
	char name[ 512 ];
};

static bool EnqueueIcarus( const char *value, const char *parent, int index, idList<icarusPath_t> &scripts,
						   uint64_t &work ) {
	if ( value[ 0 ] == '\0' || idStr::Icmp( value, "none" ) == 0 || idStr::Icmp( value, "null" ) == 0 ) {
		return true;
	}
	idStr path;
	if ( !CanonicalIcarusPath( value, path ) || uint64_t( scripts.Num( ) ) + 1 > work ) {
		common->Warning( "jkxQ3Convert: ICARUS path or lookup budget exhausted in %s at %d", parent, index );
		return false;
	}
	work -= uint64_t( scripts.Num( ) ) + 1;
	common->Printf( "jkxQ3Convert: ICARUS edge %s:%d -> %s\n", parent, index, path.c_str( ) );
	for ( int i = 0; i < scripts.Num( ); ++i ) {
		if ( idStr::Cmp( scripts[ i ].name, path.c_str( ) ) == 0 ) {
			return true;
		}
	}
	if ( scripts.Num( ) == 4096 ) {
		common->Warning( "jkxQ3Convert: ICARUS graph exceeds 4096 scripts" );
		return false;
	}
	icarusPath_t record;
	idStr::Copynz( record.name, path.c_str( ), sizeof( record.name ) );
	scripts.Append( record );
	return true;
}

static bool ResolveIcarusSound( const assetSet_t &assets, const char *sample, assetReference_t &reference ) {
	char normalized[ 512 ];
	if ( !archiveView_t::Normalize( sample, normalized ) || idStr::Cmpn( normalized, "sound/", 6 ) != 0 ) {
		return false;
	}
	idStr path( normalized );
	path.StripFileExtension( );
	const idStr wave = path + ".wav";
	const idStr mp3	 = path + ".mp3";
	return assets.Find( wave, reference ) || assets.Find( mp3, reference );
}

static bool WritePcm16Header( idFile &file, unsigned int pcmBytes, int channels, int rate ) {
	return pcmBytes > 0 && file.Write( "RIFF", 4 ) == 4 && file.WriteUnsignedInt( 36 + pcmBytes ) == 4 &&
		   file.Write( "WAVEfmt ", 8 ) == 8 && file.WriteUnsignedInt( 16 ) == 4 && file.WriteUnsignedShort( 1 ) == 2 &&
		   file.WriteUnsignedShort( channels ) == 2 && file.WriteUnsignedInt( rate ) == 4 &&
		   file.WriteUnsignedInt( rate * channels * 2 ) == 4 && file.WriteUnsignedShort( channels * 2 ) == 2 &&
		   file.WriteUnsignedShort( 16 ) == 2 && file.Write( "data", 4 ) == 4 && file.WriteUnsignedInt( pcmBytes ) == 4;
}

static bool WriteDecodedMp3( const idList<unsigned char> &bytes, idFile &file, uint64_t outputLimit ) {
	int		  inputBytes = bytes.Num( );
	const int id3v1Size	 = 128;
	// Short Raven cues can end before minimp3's initial frame-sync window.
	// Pass only audio bytes so the trailing ID3v1 tag cannot look like a bad frame.
	if ( inputBytes >= id3v1Size && memcmp( bytes.Ptr( ) + inputBytes - id3v1Size, "TAG", 3 ) == 0 ) {
		inputBytes -= id3v1Size;
	}
	const unsigned char blank[ 44 ] = { 0 };
	if ( outputLimit < sizeof( blank ) || file.Write( blank, sizeof( blank ) ) != sizeof( blank ) ) {
		return false;
	}
	mp3dec_t decoder;
	mp3dec_init( &decoder );
	int			 offset	  = 0;
	int			 channels = 0;
	int			 rate	  = 0;
	unsigned int pcmBytes = 0;
	while ( offset < inputBytes ) {
		mp3dec_frame_info_t frame = { };
		mp3d_sample_t		samples[ MINIMP3_MAX_SAMPLES_PER_FRAME ];
		const int frames = mp3dec_decode_frame( &decoder, bytes.Ptr( ) + offset, inputBytes - offset, samples, &frame );
		if ( frame.frame_bytes <= 0 || frame.frame_bytes > inputBytes - offset ) {
			break;
		}
		offset += frame.frame_bytes;
		if ( frames == 0 ) {
			continue;
		}
		if ( frame.channels < 1 || frame.channels > 2 || frame.hz <= 0 || frame.hz > 48000 ||
			 frames > MINIMP3_MAX_SAMPLES_PER_FRAME / frame.channels ||
			 ( channels != 0 && ( channels != frame.channels || rate != frame.hz ) ) ) {
			return false;
		}
		channels					   = frame.channels;
		rate						   = frame.hz;
		const int		   sampleCount = frames * channels;
		const unsigned int blockBytes  = sampleCount * 2;
		if ( blockBytes > 64u * 1024u * 1024u - pcmBytes ||
			 sizeof( blank ) + uint64_t( pcmBytes ) + blockBytes > outputLimit ) {
			return false;
		}
		unsigned char pcm[ 2 * MINIMP3_MAX_SAMPLES_PER_FRAME ];
		for ( int i = 0; i < sampleCount; ++i ) {
			const unsigned short sample = static_cast<unsigned short>( samples[ i ] );
			pcm[ i * 2 ]				= static_cast<unsigned char>( sample );
			pcm[ i * 2 + 1 ]			= static_cast<unsigned char>( sample >> 8 );
		}
		if ( file.Write( pcm, blockBytes ) != int( blockBytes ) ) {
			return false;
		}
		pcmBytes += blockBytes;
	}
	return file.Seek( 0, FS_SEEK_SET ) == 0 && WritePcm16Header( file, pcmBytes, channels, rate );
}

static unsigned int ReadWaveU32( const unsigned char *bytes ) {
	return unsigned( bytes[ 0 ] ) | unsigned( bytes[ 1 ] ) << 8 | unsigned( bytes[ 2 ] ) << 16 |
		   unsigned( bytes[ 3 ] ) << 24;
}

static bool WriteExpandedPcm8( const idList<unsigned char> &bytes, idFile &file, uint64_t outputLimit ) {
	const unsigned char *header	  = bytes.Ptr( );
	const unsigned char	 format[] = { 1, 0, 1, 0 };
	const unsigned char	 layout[] = { 1, 0, 8, 0 };
	if ( bytes.Num( ) < 44 || memcmp( header, "RIFF", 4 ) != 0 ||
		 ReadWaveU32( header + 4 ) != unsigned( bytes.Num( ) - 8 ) || memcmp( header + 8, "WAVEfmt ", 8 ) != 0 ||
		 ReadWaveU32( header + 16 ) != 16 || memcmp( header + 20, format, sizeof( format ) ) != 0 ||
		 memcmp( header + 32, layout, sizeof( layout ) ) != 0 || memcmp( header + 36, "data", 4 ) != 0 ) {
		return false;
	}
	const unsigned int rate	 = ReadWaveU32( header + 24 );
	const unsigned int count = ReadWaveU32( header + 40 );
	if ( rate == 0 || rate > 48000 || ReadWaveU32( header + 28 ) != rate || count > unsigned( bytes.Num( ) - 44 ) ||
		 44u + uint64_t( count ) * 2 > outputLimit || !WritePcm16Header( file, count * 2, 1, int( rate ) ) ) {
		return false;
	}
	unsigned char pcm[ 2048 ];
	for ( unsigned int offset = 0; offset < count; ) {
		const unsigned int remaining = count - offset;
		const unsigned int block	 = remaining < sizeof( pcm ) / 2 ? remaining : sizeof( pcm ) / 2;
		for ( unsigned int i = 0; i < block; ++i ) {
			pcm[ i * 2 ]	 = 0;
			pcm[ i * 2 + 1 ] = header[ 44 + offset + i ] ^ 0x80;
		}
		if ( file.Write( pcm, block * 2 ) != int( block * 2 ) ) {
			return false;
		}
		offset += block;
	}
	return true;
}

static bool ExportResolvedSound( assetSet_t &assets, const assetReference_t &reference, const idStr &output,
								 uint64_t inputLimit, uint64_t *outputBudget, uint64_t *workBudget, bool expandPcm8 ) {
	idList<unsigned char> bytes;
	const uint64_t		  maxInput = 16u * 1024u * 1024u;
	if ( !assets.Read( reference, bytes, inputLimit < maxInput ? inputLimit : maxInput ) ) {
		common->Warning( "jkxQ3Convert: cannot read retail sound '%s'", reference.name );
		return false;
	}
	const uint64_t work = assets.Diagnostic( ).references + uint64_t( bytes.Num( ) );
	if ( workBudget != NULL ) {
		if ( work > *workBudget ) {
			return false;
		}
		*workBudget -= work;
	}
	const idStr pending = output + ".pending";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: sound output already exists: %s", output.c_str( ) );
		return false;
	}
	bool success;
	uint64_t written = 0;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		const bool	mp3 = idStr::CheckExtension( reference.name, ".mp3" );
		const uint64_t outputLimit = outputBudget != NULL ? *outputBudget : 128u * 1024u * 1024u;
		success =
			static_cast<idFile *>( file ) != NULL &&
			( mp3		   ? WriteDecodedMp3( bytes, *static_cast<idFile *>( file ), outputLimit )
			  : expandPcm8 ? WriteExpandedPcm8( bytes, *static_cast<idFile *>( file ), outputLimit )
						   : bytes.Num( ) >= 44 && uint64_t( bytes.Num( ) ) <= outputLimit &&
								 memcmp( bytes.Ptr( ), "RIFF", 4 ) == 0 && memcmp( bytes.Ptr( ) + 8, "WAVE", 4 ) == 0 &&
								 file->Write( bytes.Ptr( ), bytes.Num( ) ) == bytes.Num( ) ) &&
			file->Sync( );
		if ( success ) {
			// The permanent file counts the rewritten WAV header a second time.
			written = uint64_t( file->Length( ) ) - ( mp3 ? 44 : 0 );
		}
	}
	if ( outputBudget != NULL ) {
		*outputBudget -= written;
	}
	if ( !success || !fileSystem->PromoteFile( pending, output ) ) {
		fileSystem->RemoveFileChecked( pending );
		common->Warning( "jkxQ3Convert: sound export failed for '%s'", reference.name );
		return false;
	}
	common->Printf( "jkxQ3Convert: exported sound '%s' -> %s\n", reference.name, output.c_str( ) );
	return true;
}

static void ExportRoq( const char *base, const char *member, const char *stem ) {
	assetSet_t		 assets;
	assetReference_t reference;
	char			 logical[ 512 ];
	if ( !idGameDirPolicy::IsPortableSegment( stem ) || !archiveView_t::Normalize( member, logical ) ||
		 idStr::Cmpn( logical, "video/", 6 ) != 0 || !idStr::CheckExtension( logical, ".roq" ) ||
		 !OpenSources( base, assets ) || !assets.Find( logical, reference ) ) {
		common->Warning( "jkxQ3Convert: invalid or missing RoQ '%s'", member );
		return;
	}
	idList<unsigned char> bytes;
	if ( !assets.Read( reference, bytes, MAX_ROQ_BYTES ) || bytes.Num( ) < 8 ) {
		common->Warning( "jkxQ3Convert: could not read bounded RoQ '%s'", logical );
		return;
	}
	roqInfo_t info;
	uint64_t  work = bspSettings_t( ).maximumReferences;
	if ( !InspectRoq( bytes, info, work ) ) {
		common->Warning( "jkxQ3Convert: invalid RoQ stream '%s' at byte %d", logical, info.offset );
		return;
	}
	const idStr output	= outputNamespace.Assets( "video" ) + stem + ".roq";
	const idStr pending = output + ".pending";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: RoQ output already exists: %s", output.c_str( ) );
		return;
	}
	bool written;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		written = static_cast<idFile *>( file ) != NULL && file->Write( bytes.Ptr( ), bytes.Num( ) ) == bytes.Num( ) &&
				  file->Sync( );
	}
	if ( !written || !fileSystem->PromoteFile( pending, output ) ) {
		fileSystem->RemoveFileChecked( pending );
		common->Warning( "jkxQ3Convert: failed to publish RoQ '%s'", output.c_str( ) );
		return;
	}
	common->Printf( "jkxQ3Convert: exported RoQ '%s' -> %s (%ux%u, %d frames, rate %u, %d audio chunks)\n", logical,
					output.c_str( ), info.width, info.height, info.frames, info.rate, info.audioChunks );
}

static bool PublishGeneratedFile( const idStr &output, const void *data, int length ) {
	const idStr pending = output + ".pending";
	bool		written;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		written = static_cast<idFile *>( file ) != NULL && file->Write( data, length ) == length && file->Sync( );
	}
	if ( !written || !fileSystem->PromoteFile( pending, output ) ) {
		fileSystem->RemoveFileChecked( pending );
		return false;
	}
	return true;
}

static const char *const kejimObjectiveIds[] = { "KEJIM_POST_OBJ1", "KEJIM_POST_OBJ2", "KEJIM_BASE_OBJ1",
												 "KEJIM_BASE_OBJ2", "KEJIM_BASE_OBJ3", "KEJIM_POST_OBJ3",
												 "KEJIM_POST_OBJ4", "KEJIM_POST_OBJ5", "MISSIONFAILED_JAN" };
static const int		 kejimObjectiveCount = sizeof( kejimObjectiveIds ) / sizeof( kejimObjectiveIds[ 0 ] );

static const struct {
	const char *field;
	const char *language;
} jk2ObjectiveLanguages[] = { { "TEXT_LANGUAGE1", "english" }, { "TEXT_LANGUAGE2", "french" },
							  { "TEXT_LANGUAGE3", "german" },  { "TEXT_LANGUAGE4", "british" },
							  { "TEXT_LANGUAGE7", "italian" }, { "TEXT_LANGUAGE8", "spanish" } };

static const int jk2ObjectiveLanguageCount = sizeof( jk2ObjectiveLanguages ) / sizeof( jk2ObjectiveLanguages[ 0 ] );

struct jk2ObjectiveText_t {
	int	  stringId = 0;
	idStr texts[ jk2ObjectiveLanguageCount ];
};

static bool ReadJK2ObjectiveText( assetSet_t &assets, const char *member, jk2ObjectiveText_t *objectives,
								  const char *const *ids = kejimObjectiveIds, int count = kejimObjectiveCount ) {
	assetReference_t	  reference;
	idList<unsigned char> bytes;
	if ( !assets.Find( member, reference ) || !assets.Read( reference, bytes, 1024u * 1024u ) || bytes.Num( ) == 0 ) {
		return false;
	}
	bytes.Append( 0 );
	int					version = 0;
	int					package = -1;
	int					index	= -1;
	jk2ObjectiveText_t *entry	= NULL;
	for ( int offset = 0; offset < bytes.Num( ) - 1; ) {
		const int start = offset;
		while ( offset < bytes.Num( ) - 1 && bytes[ offset ] != '\n' ) {
			++offset;
		}
		bytes[ offset ] = 0;
		idLexer lexer( LEXFL_NOSTRINGCONCAT | LEXFL_NOFATALERRORS );
		idToken key;
		if ( offset > start &&
			 !lexer.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) + start ), offset - start, member ) ) {
			return false;
		}
		++offset;
		if ( !lexer.IsLoaded( ) || !lexer.ReadToken( &key ) ) {
			continue;
		}
		if ( key == "VERSION" ) {
			version = lexer.ParseInt( );
		} else if ( key == "ID" ) {
			package = lexer.ParseInt( );
		} else if ( key == "INDEX" ) {
			index = lexer.ParseInt( );
			entry = NULL;
		} else if ( key == "}" ) {
			entry = NULL;
		} else if ( key == "REFERENCE" && index >= 0 ) {
			idToken id;
			if ( !lexer.ReadTokenOnLine( &id ) || package < 0 || package > 255 || index > 255 ) {
				return false;
			}
			for ( int i = 0; i < count; ++i ) {
				if ( id.Icmp( ids[ i ] ) == 0 ) {
					entry = &objectives[ i ];
					if ( entry->stringId != 0 ) {
						return false;
					}
					entry->stringId = 90000000 + package * 256 + index;
					break;
				}
			}
		} else if ( entry != NULL ) {
			for ( int i = 0; i < jk2ObjectiveLanguageCount; ++i ) {
				if ( key == jk2ObjectiveLanguages[ i ].field ) {
					idToken value;
					if ( !entry->texts[ i ].IsEmpty( ) || !lexer.ReadTokenOnLine( &value ) || value.type != TT_STRING ||
						 value.Length( ) > 4096 ) {
						return false;
					}
					entry->texts[ i ] = value;
					break;
				}
			}
		}
		if ( lexer.HadError( ) ) {
			return false;
		}
	}
	return version == 1 && package >= 0 && package <= 255;
}

static void AppendJK2ObjectiveString( idStr &table, int id, const idStr &value ) {
	table += va( "\"#str_%d\" \"", id );
	for ( int i = 0; i < value.Length( ); ++i ) {
		const char ch = value[ i ];
		switch ( ch ) {
			case '"':
				table += "\\\"";
				break;
			case '\\':
				table += "\\\\";
				break;
			case '\n':
				table += "\\n";
				break;
			case '\r':
				table += "\\r";
				break;
			case '\t':
				table += "\\t";
				break;
			default:
				table.Append( ch );
				break;
		}
	}
	table += "\"\n";
}

static bool PublishJK2ObjectiveFile( const idStr &path, const void *bytes, int length, idStrList &owned ) {
	if ( fileSystem->ReadFile( path, NULL ) >= 0 || !PublishGeneratedFile( path, bytes, length ) ) {
		common->Warning( "jkxQ3Convert: cannot publish objective asset '%s'", path.c_str( ) );
		return false;
	}
	owned.Append( path );
	return true;
}

static bool ExportJK2SceneCaptions( assetSet_t &assets, const char *sourceBsp, const char *stem,
									const idList<icarusSoundEntry_t> &sounds, idStrList &owned ) {
	idStr packageName = sourceBsp;
	packageName.BackSlashesToSlashes( );
	packageName.StripPath( );
	packageName.StripFileExtension( );
	const idStr		 member = idStr( "strip/" ) + packageName + ".sp";
	assetReference_t source;
	if ( !assets.Find( member, source ) ) {
		common->Printf( "jkxQ3Convert: no retail caption package '%s'\n", member.c_str( ) );
		return true;
	}
	idList<unsigned char> bytes;
	if ( !assets.Read( source, bytes, 1024u * 1024u ) || bytes.Num( ) == 0 ) {
		return false;
	}
	bytes.Append( 0 );
	jk2ObjectiveText_t captions[ 256 ];
	idStr			   references[ 256 ];
	int				   package = -1;
	int				   index   = -1;
	for ( int offset = 0; offset < bytes.Num( ) - 1; ) {
		const int start = offset;
		while ( offset < bytes.Num( ) - 1 && bytes[ offset ] != '\n' ) {
			++offset;
		}
		bytes[ offset ]	   = 0;
		const int	length = offset++ - start;
		const char *line   = reinterpret_cast<const char *>( bytes.Ptr( ) + start );
		if ( length == 0 ) {
			continue;
		}
		idLexer lexer( LEXFL_ONLYSTRINGS | LEXFL_NOFATALERRORS );
		idToken key;
		if ( !lexer.LoadMemory( line, length, member ) || !lexer.ReadToken( &key ) ) {
			continue;
		}
		if ( key == "ID" || key == "INDEX" ) {
			idToken value;
			if ( !lexer.ReadTokenOnLine( &value ) || !idStr::IsNumeric( value ) || value.Length( ) > 3 ||
				 atoi( value ) < 0 || atoi( value ) > 255 ) {
				return false;
			}
			if ( key == "ID" ) {
				package = atoi( value );
			} else {
				index = atoi( value );
			}
		} else if ( key == "REFERENCE" && index >= 0 ) {
			idToken reference;
			if ( !lexer.ReadTokenOnLine( &reference ) || !references[ index ].IsEmpty( ) ) {
				return false;
			}
			references[ index ] = reference;
		} else if ( index >= 0 ) {
			for ( int language = 0; language < jk2ObjectiveLanguageCount; ++language ) {
				if ( key != jk2ObjectiveLanguages[ language ].field ) {
					continue;
				}
				// StripEd includes literal quotation marks inside the outer quotes.
				const char *first = line + lexer.GetFileOffset( );
				while ( *first == ' ' || *first == '\t' ) {
					++first;
				}
				const char *last = strrchr( first, '"' );
				if ( *first != '"' || last == NULL || last <= first || last - first > 8192 ) {
					return false;
				}
				captions[ index ].texts[ language ] = idStr( first + 1, 0, int( last - first - 1 ) );
				break;
			}
		}
	}
	if ( package < 0 ) {
		return false;
	}

	idStr declarations;
	bool  used[ 256 ] = { };
	int	  count		  = 0;
	for ( int i = 0; i < sounds.Num( ); ++i ) {
		const icarusSoundEntry_t &sound = sounds[ i ];
		if ( sound.music || sound.looping ) {
			continue;
		}
		idStr reference = sound.reference.name;
		reference.StripPath( );
		reference.StripFileExtension( );
		for ( int j = 0; j < 256; ++j ) {
			if ( reference.Icmp( references[ j ] ) != 0 || captions[ j ].texts[ 0 ].IsEmpty( ) ) {
				continue;
			}
			idStr shader = sound.path;
			shader.StripFileExtension( );
			const int id = 90000000 + package * 256 + j;
			declarations += va( "lipSync %s\n{\ntext \"#str_%d\"\n}\n", shader.c_str( ), id );
			common->Printf( "jkxQ3Convert: caption %s -> %s (#str_%d)\n", reference.c_str( ), shader.c_str( ), id );
			used[ j ] = true;
			++count;
			break;
		}
	}
	if ( count > 0 ) {
		const idStr declPath = va( "lipsync/%s_captions.lipsync", stem );
		if ( !PublishJK2ObjectiveFile( declPath, declarations.c_str( ), declarations.Length( ), owned ) ) {
			return false;
		}
		for ( int language = 0; language < jk2ObjectiveLanguageCount; ++language ) {
			idStr table;
			for ( int j = 0; j < 256; ++j ) {
				if ( used[ j ] && !captions[ j ].texts[ language ].IsEmpty( ) ) {
					AppendJK2ObjectiveString( table, 90000000 + package * 256 + j, captions[ j ].texts[ language ] );
				}
			}
			if ( !table.IsEmpty( ) ) {
				table = idStr( "{\n" ) + table + "}\n";
				const idStr path =
					va( "strings/%s_%s_captions.lang", jk2ObjectiveLanguages[ language ].language, stem );
				if ( !PublishJK2ObjectiveFile( path, table.c_str( ), table.Length( ), owned ) ) {
					return false;
				}
			}
		}
	}
	common->Printf( "jkxQ3Convert: exported %d JK2 scene caption cues from '%s'\n", count, member.c_str( ) );
	return true;
}

static bool WriteJK2ObjectivePresentation( assetSet_t &assets, idStrList &owned ) {
	jk2ObjectiveText_t objectives[ kejimObjectiveCount ];
	if ( !ReadJK2ObjectiveText( assets, "strip/objectives.sp", objectives ) ||
		 !ReadJK2ObjectiveText( assets, "strip/sp_ingame.sp", objectives ) ) {
		return false;
	}
	idStr definition = "entityDef jk2_presentation\n{\n";
	for ( int i = 0; i < kejimObjectiveCount; ++i ) {
		if ( objectives[ i ].stringId == 0 || objectives[ i ].texts[ 0 ].IsEmpty( ) ) {
			common->Warning( "jkxQ3Convert: missing retail objective text '%s'", kejimObjectiveIds[ i ] );
			return false;
		}
		definition += va( "\"%s_%s\" \"#str_%d\"\n", i == kejimObjectiveCount - 1 ? "failure" : "objective",
						  kejimObjectiveIds[ i ], objectives[ i ].stringId );
	}
	idStr			  materials;
	const char *const colors[] = { "red", "green", "blue" };
	for ( int i = 0; i < int( sizeof( colors ) / sizeof( colors[ 0 ] ) ); ++i ) {
		const idStr			  source = va( "textures/system/securitycode_%s.jpg", colors[ i ] );
		const idStr			  image	 = va( "guis/assets/jkx/jk2/objectives/securitycode_%s", colors[ i ] );
		assetReference_t	  reference;
		idList<unsigned char> bytes;
		if ( !assets.Find( source, reference ) || !assets.Read( reference, bytes, 1024u * 1024u ) ||
			 !PublishJK2ObjectiveFile( image + ".jpg", bytes.Ptr( ), bytes.Num( ), owned ) ) {
			return false;
		}
		definition += va( "\"image_KEJIM_POST_OBJ%d\" \"%s\"\n", i + 3, image.c_str( ) );
		materials += image + "\n{\n{\nblend blend\nnopicmip\nmap " + image + ".jpg\n}\n}\n";
	}
	for ( int i = 0; i < jk2ObjectiveLanguageCount; ++i ) {
		idStr table;
		for ( int j = 0; j < kejimObjectiveCount; ++j ) {
			if ( !objectives[ j ].texts[ i ].IsEmpty( ) ) {
				AppendJK2ObjectiveString( table, objectives[ j ].stringId, objectives[ j ].texts[ i ] );
			}
		}
		// The native language loader decodes legacy Western tables as Windows-1252.
		if ( !table.IsEmpty( ) ) {
			table			 = idStr( "{\n" ) + table + "}\n";
			const idStr path = va( "strings/%s_jkx_objectives.lang", jk2ObjectiveLanguages[ i ].language );
			if ( !PublishJK2ObjectiveFile( path, table.c_str( ), table.Length( ), owned ) ) {
				return false;
			}
		}
	}
	definition += "}\n";
	return PublishJK2ObjectiveFile( "materials/jk2_presentation.mtr", materials.c_str( ), materials.Length( ),
									owned ) &&
		   PublishJK2ObjectiveFile( "def/presentation.def", definition.c_str( ), definition.Length( ), owned );
}

static void ExportJK2ObjectivePresentation( const char *base ) {
	assetSet_t assets;
	idStrList  owned;
	if ( !OpenSources( base, assets ) || !WriteJK2ObjectivePresentation( assets, owned ) ) {
		for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
			fileSystem->RemoveFileChecked( owned[ i ] );
		}
		common->Warning( "jkxQ3Convert: failed to export JK2 objective presentation" );
		return;
	}
	common->Printf( "jkxQ3Convert: exported JK2 objective presentation (%d text entries, three clearance images)\n",
					kejimObjectiveCount );
}

static bool ExportIcarusSoundShader( const idStr &sample, idStr &output, uint64_t &outputBudget, bool music,
									 bool globalVoice, bool looping ) {
	idStr shader = sample;
	shader.StripFileExtension( );
	idStr basename = shader;
	basename.StripPath( );
	// Native sound declarations are discovered only at the top level of sound/.
	output = idStr( "sound/" ) + outputNamespace.assets + "_" + basename + ".sndshd";
	// Raven starts attenuation at 256 * 1.35 units and drops to zero after another 1 / 0.004 units.
	// The native sound curve uses the same endpoints with its own interpolation and occlusion.
	const char *parameters = music ? "\tglobal\n\tlooping\n\tnoRandomStart\n\tsoundClass 3\n"
								   : ( globalVoice ? "\tglobal\n" : "\tminDistance 345.6\n\tmaxDistance 595.6\n" );
	const char *loopParameters = looping && !music ? "\tlooping\n\tnoRandomStart\n" : "";
	const idStr decl		   = shader + "\n{\n" + parameters + loopParameters + "\t" + sample + "\n}\n";
	if ( uint64_t( decl.Length( ) ) > outputBudget || fileSystem->ReadFile( output, NULL ) >= 0 ||
		 fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ||
		 !PublishGeneratedFile( output, decl.c_str( ), decl.Length( ) ) ) {
		common->Warning( "jkxQ3Convert: cannot publish ICARUS sound shader '%s'", output.c_str( ) );
		return false;
	}
	outputBudget -= uint64_t( decl.Length( ) );
	return true;
}

static void ExportJK2Crawl( const char *base ) {
	static const char *const imageNames[]	= { "tc_engl", "tc_francais", "tc_deutsch", "tc_espanol", "tc_taiwanese" };
	static const char *const languages[]	= { "english", "french", "german", "spanish", "taiwanese" };
	static const char		 materialPath[] = "materials/jk2/jk2_crawl.mtr";
	static const char		 soundPath[]	= "sound/jk2_crawl.sndshd";
	static const char		 musicPath[]	= "sound/jk2/jk2_crawl.wav";
	static const char		 defPath[]		= "def/jk2_opening_movies.def";
	static const char		 soundDecl[]	= "jk2/crawl_music\n{\nglobal\nsound/jk2/jk2_crawl.wav\n}\n"
											  "jkx/jk2/video/jk0101\n{\nglobal\nvideo/jk2/jk0101.roq\n}\n";
	const int				 languageCount = int( sizeof( imageNames ) / sizeof( imageNames[ 0 ] ) );
	assetSet_t				 assets;
	assetReference_t		 music;
	if ( !OpenSources( base, assets ) || !assets.Find( "music/cinematic_1.mp3", music ) ) {
		common->Warning( "jkxQ3Convert: missing JK2 opening crawl music" );
		return;
	}
	idList<idStr> owned;
	idStr		  materials = "jkx/jk2/video/jk0101_sw\n{\n{\nvideoMap hold video/jk2/jk0101_sw.roq\ncolored\n}\n}\n"
							  "jkx/jk2/video/jk0101\n{\n{\nvideoMap video/jk2/jk0101.roq\ncolored\n}\n}\n";
	idStr		  definitions = "entityDef video_jk0101\n{\n\"video_material\" \"jkx/jk2/video/jk0101\"\n\"video_ms\" "
								"\"14534\"\n\"has_audio\" \"1\"\n}\n"
								"entityDef video_jk0101_sw\n{\n\"video_material\" \"jkx/jk2/video/jk0101_sw\"\n\"video_ms\" "
								"\"11367\"\n\"duration_ms\" \"81000\"\n"
								"\"has_audio\" \"1\"\n\"audio\" \"jk2/crawl_music\"\n\"crawl\" \"1\"\n\"crawl_start_ms\" "
								"\"9000\"\n\"crawl_fade_ms\" \"2480\"\n\"crawl_uv_per_ms\" \"0.000015\"\n";
	bool		  success = true;
	for ( int i = 0; i < languageCount && success; ++i ) {
		const idStr		 member = idStr( "menu/video/" ) + imageNames[ i ] + ".tga";
		assetReference_t image;
		if ( !assets.Find( member, image ) ) {
			success = i != 0;
			continue;
		}
		const idStr				output = idStr( "textures/jk2/jk2_crawl/" ) + imageNames[ i ] + ".tga";
		idList<byte>			bytes;
		idList<byte>			decoded;
		int						width;
		int						height;
		imageDecodeDiagnostic_t diagnostic;
		success = fileSystem->ReadFile( output, NULL ) < 0 && fileSystem->ReadFile( output + ".pending", NULL ) < 0 &&
				  assets.Read( image, bytes, 16u * 1024u * 1024u ) &&
				  R_DecodeTgaMemory( bytes.Ptr( ), bytes.Num( ), decoded, width, height, imageDecodeSettings_t( ),
									 diagnostic ) &&
				  PublishGeneratedFile( output, bytes.Ptr( ), bytes.Num( ) );
		if ( success ) {
			owned.Append( output );
			char declaration[ 256 ];
			idStr::snPrintf(
				declaration, sizeof( declaration ),
				"jk2/crawl/%s\n{\nnoShadows\nnoOverlays\n{\nblend blend\nmap %s\nclamp\nvertexColor\n}\n}\n",
				languages[ i ], output.c_str( ) );
			materials += declaration;
			idStr::snPrintf( declaration, sizeof( declaration ), "\"crawl_%s\" \"jk2/crawl/%s\"\n", languages[ i ],
							 languages[ i ] );
			definitions += declaration;
			common->Printf( "jkxQ3Convert: crawl artwork %s (%dx%d)\n", languages[ i ], width, height );
		}
	}
	definitions += "}\n";
	const char *const declarations[]	 = { materialPath, soundPath, defPath };
	const char *const declarationsText[] = { materials.c_str( ), soundDecl, definitions.c_str( ) };
	for ( int i = 0; i < 3 && success; ++i ) {
		const idStr output = declarations[ i ];
		success = fileSystem->ReadFile( output, NULL ) < 0 && fileSystem->ReadFile( output + ".pending", NULL ) < 0 &&
				  PublishGeneratedFile( output, declarationsText[ i ], int( strlen( declarationsText[ i ] ) ) );
		if ( success ) {
			owned.Append( output );
		}
	}
	if ( success && ExportResolvedSound( assets, music, musicPath ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 opening crawl artwork and music\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 crawl export failed; incomplete owned outputs removed" );
}

static void ExportIcarusSound( const char *base, const char *member, const char *stem ) {
	if ( !idGameDirPolicy::IsPortableSegment( stem ) ) {
		common->Warning( "jkxQ3Convert: invalid sound output stem" );
		return;
	}
	assetSet_t		 assets;
	assetReference_t reference;
	if ( !OpenSources( base, assets ) || !ResolveIcarusSound( assets, member, reference ) ) {
		common->Warning( "jkxQ3Convert: cannot find retail sound '%s'", member );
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
		if ( WriteIcarusScript( view, "audit", NULL, translation, CollectCampaignSound, &soundContext ) ) {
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
		if ( AdmitMissingKejimPatrolVoice( sample, offset, path ) ) {
			return true;
		}
		common->Warning( "jkxQ3Convert: cannot resolve ICARUS sample '%s' at byte %d", sample, offset );
		return false;
	}
	if ( exporter.linked ) {
		// Instruction offsets are local to each source script in the closure.
		idStr::snPrintf( path, sizeof( path ), "sound/jk2/%s_run_%d", exporter.stem, exporter.entries.Num( ) );
	} else {
		idStr::snPrintf( path, sizeof( path ), "sound/jk2/%s_%d", exporter.stem, offset );
	}
	icarusSoundEntry_t entry = { reference, idStr( path ) + ".wav", mode };
	exporter.entries.Append( entry );
	return true;
}

static void IcarusTranslate( const char *base, const char *member, const char *stem ) {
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
	if ( !view.Open( bytes.Ptr( ), bytes.Num( ) ) ) {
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
				  WriteIcarusScript( view, stem, file, result, CollectIcarusSound, &sounds ) && file->Sync( );
	}
	if ( !success && result.opcode == ravenIcarus::ID_RUN && !result.writeFailed ) {
		sounds.entries.Clear( );
		sounds.linked					= true;
		campaignRunContext_t runContext = { assets, workBudget };
		idFileLocal			 file( fileSystem->OpenFileWrite( pending ) );
		success = static_cast<idFile *>( file ) != NULL &&
				  WriteIcarusScriptWithRuns( view, reference.name, stem, file, result, failurePath, workBudget,
											 LoadCampaignIcarusRun, &runContext, CollectIcarusSound, &sounds ) &&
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
				success = ExportIcarusSoundShader( sound.path, shader, outputBudget, false,
												   sound.mode == ICARUS_SOUND_GLOBAL );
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

static bool BindStaticMd3Materials( assetSet_t &assets, const idList<surfaceMesh_t> &meshes, const char *stem,
									uint64_t meshBytes, idList<idStr> &names, idList<const char *> &materials,
									idList<idStr> &owned, uint64_t &work, uint64_t &outputBudget,
									const char *entityModeShader, bool viewWeapon = false ) {
	librarySettings_t options;
	const uint64_t bindingBytes = uint64_t( meshes.Num( ) ) * ( 2 * sizeof( idStr ) + sizeof( const char * ) + 1024 );
	if ( meshBytes + bindingBytes >= options.shaders.limits.memoryLimit ) {
		return false;
	}
	options.shaders.limits.memoryLimit -= size_t( meshBytes + bindingBytes );
	options.shaders.limits.maximumReferences = work;
	shaderLibrary_t library;
	if ( !library.Open( assets, options ) || library.Diagnostic( ).references > work ) {
		common->Warning( "jkxQ3Convert: cannot index native MD3 material sources" );
		return false;
	}
	work -= library.Diagnostic( ).references;
	const shaderView_t			implicitSource;
	const idList<unsigned char> implicitBytes;
	uint64_t					imageWork = outputBudget;
	names.SetNum( meshes.Num( ) );
	materials.SetNum( meshes.Num( ) );
	idList<idStr> sourceNames;
	sourceNames.SetNum( meshes.Num( ) );
	for ( int surface = 0; surface < meshes.Num( ); ++surface ) {
		char normalized[ 512 ];
		if ( !archiveView_t::Normalize( meshes[ surface ].shader.name, normalized ) ) {
			return false;
		}
		const int				   definitionIndex = library.FindModelShader( normalized );
		const libraryDefinition_t *definition	   = library.Definition( definitionIndex );
		const libraryFile_t		  *source		   = definition != NULL ? library.File( definition->file ) : NULL;
		if ( definition != NULL && source == NULL ) {
			return false;
		}
		sourceNames[ surface ] = definition != NULL ? definition->name : normalized;
		int shared			   = 0;
		while ( shared < surface && sourceNames[ shared ] != sourceNames[ surface ] ) {
			++shared;
		}
		if ( shared < surface ) {
			materials[ surface ] = materials[ shared ];
			continue;
		}
		const idStr materialStem = idStr( stem ) + va( "_md3_%d", surface );
		uint64_t	otherHeld	 = meshBytes + bindingBytes + library.MemoryBytes( );
		if ( source != NULL ) {
			otherHeld -= source->view.MemoryBytes( ) + uint64_t( source->bytes.NumAllocated( ) );
		}
		if ( !ExportMaterial( assets, source != NULL ? source->view : implicitSource,
							  source != NULL ? source->bytes : implicitBytes,
							  definition != NULL ? definition->shader : -1, otherHeld, materialStem, names[ surface ],
							  owned, work, outputBudget, imageWork, definition == NULL ? normalized : NULL, NULL, false,
							  NULL, entityModeShader != NULL && sourceNames[ surface ].Icmp( entityModeShader ) == 0,
							  false, false, viewWeapon ) ||
			 names[ surface ].IsEmpty( ) ) {
			common->Warning( "jkxQ3Convert: failed MD3 shader '%s' on surface %d", normalized, surface );
			return false;
		}
		materials[ surface ] = names[ surface ].c_str( );
	}
	return true;
}

static bool ExportStaticMd3( const char *base, const char *member, const char *stem, idList<idStr> *published,
							 const char *entityModeShader, const placedMd3Export_t *placed ) {
	char logical[ 512 ];
	if ( !idGameDirPolicy::IsPortableSegment( stem ) || strlen( stem ) > 180 ||
		 !archiveView_t::Normalize( member, logical ) || idStr::Cmpn( logical, "models/", 7 ) != 0 ||
		 !idStr::CheckExtension( logical, ".md3" ) ) {
		common->Warning( "jkxQ3Convert: expected a models/ MD3 member and a portable output stem" );
		return false;
	}
	const idStr output	= outputNamespace.Assets( "models" ) + stem + ".lwo";
	const idStr pending = output + ".pending";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: MD3 output already exists: %s", output.c_str( ) );
		return false;
	}
	assetSet_t			  localAssets;
	assetSet_t			 &assets = placed != NULL ? placed->assets : localAssets;
	assetReference_t	  reference;
	idList<unsigned char> bytes;
	bspSettings_t		  limits;
	const uint64_t		  held = placed != NULL ? placed->held : 0;
	if ( held >= limits.memoryLimit ) {
		return false;
	}
	limits.memoryLimit -= size_t( held );
	if ( placed != NULL ) {
		limits.maximumReferences = placed->work;
	}
	if ( ( placed == NULL && !OpenSources( base, assets, limits ) ) || !assets.Find( logical, reference ) ||
		 !assets.Read( reference, bytes, 64u * 1024u * 1024u ) || assets.MemoryBytes( ) >= limits.memoryLimit ||
		 assets.Diagnostic( ).references > limits.maximumReferences ) {
		common->Warning( "jkxQ3Convert: cannot read retail MD3 %s", logical );
		return false;
	}
	limits.memoryLimit -= size_t( assets.MemoryBytes( ) );
	limits.maximumReferences -= assets.Diagnostic( ).references;
	idList<surfaceMesh_t> meshes;
	if ( !ReadStaticMd3( bytes.Ptr( ), bytes.Num( ), limits, meshes ) ) {
		common->Warning( "jkxQ3Convert: malformed or unsupported static MD3 %s", logical );
		return false;
	}
	bytes.Clear( );

	uint64_t meshBytes = uint64_t( meshes.NumAllocated( ) ) * sizeof( surfaceMesh_t );
	uint64_t work	   = limits.maximumReferences;
	for ( int i = 0; i < meshes.Num( ); ++i ) {
		const surfaceMesh_t &mesh = meshes[ i ];
		meshBytes += uint64_t( mesh.vertices.NumAllocated( ) ) * sizeof( meshVertex_t ) +
					 uint64_t( mesh.indices.NumAllocated( ) ) * sizeof( int );
		work -= 1 + uint64_t( mesh.vertices.Num( ) ) + uint64_t( mesh.indices.Num( ) );
	}
	if ( placed != NULL ) {
		const mapScriptRunner_t &pose = placed->runner;
		const idMat3			 axis =
			idAngles( pose.placedAngles[ 0 ], pose.placedAngles[ 1 ], pose.placedAngles[ 2 ] ).ToMat3( );
		const float rows[ 3 ][ 3 ] = { { axis[ 0 ].x, axis[ 0 ].y, axis[ 0 ].z },
									   { axis[ 1 ].x, axis[ 1 ].y, axis[ 1 ].z },
									   { axis[ 2 ].x, axis[ 2 ].y, axis[ 2 ].z } };
		if ( !TransformStaticMd3( meshes, pose.placedScale, rows, limits, work ) ) {
			return false;
		}
	}
	uint64_t			 outputBudget = placed != NULL ? placed->output : 512u * 1024u * 1024u;
	idList<idStr>		 owned;
	idList<idStr>		 names;
	idList<const char *> materials;
	lwoReport_t			 report;
	bool				 staged = false;
	bool success = BindStaticMd3Materials( assets, meshes, stem, meshBytes + held, names, materials, owned, work,
										   outputBudget, entityModeShader );
	if ( success ) {
		lwoSettings_t settings;
		settings.geometry.limits				   = limits;
		settings.geometry.limits.maximumReferences = work;
		settings.outputLimit					   = outputBudget;
		settings.materialNames					   = materials.Ptr( );
		settings.materialNameCount				   = materials.Num( );
		idFileLocal destination( fileSystem->OpenFileWrite( pending.c_str( ) ) );
		staged	= static_cast<idFile *>( destination ) != NULL;
		success = staged && WriteLwoStaticMeshes( meshes, *destination, settings, report ) && destination->Sync( );
	}
	if ( !success || fileSystem->ReadFile( output, NULL ) >= 0 ||
		 !fileSystem->PromoteFile( pending.c_str( ), output.c_str( ) ) ) {
		bool cleaned = true;
		if ( staged ) {
			cleaned = fileSystem->RemoveFileChecked( pending.c_str( ) );
		}
		for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
			cleaned &= fileSystem->RemoveFileChecked( owned[ i ].c_str( ) );
		}
		common->Warning( "jkxQ3Convert: MD3 export failed for %s (LWO error %d, cleanup %s)", logical,
						 int( report.error ), cleaned ? "complete" : "incomplete" );
		return false;
	}
	if ( placed != NULL ) {
		placed->work   = work - report.references;
		placed->output = outputBudget - report.bytesWritten;
	}
	if ( published != NULL ) {
		for ( int i = 0; i < owned.Num( ); ++i ) {
			published->Append( owned[ i ] );
		}
		published->Append( output );
	}
	common->Printf( "jkxQ3Convert: exported static MD3 %s -> %s (%u vertices, %u triangles, %d native materials)\n",
					logical, output.c_str( ), unsigned( report.vertices ), unsigned( report.triangles ),
					report.materials );
	return true;
}

enum jk2WeaponView_t {
	JK2_VIEW_BRYAR,
	JK2_VIEW_E11,
	JK2_VIEW_BATON,
	JK2_VIEW_REPEATER,
	JK2_VIEW_FLECHETTE,
	JK2_VIEW_ROCKET,
	JK2_VIEW_DEMP2,
	JK2_VIEW_THERMAL,
	JK2_VIEW_BOWCASTER,
	JK2_VIEW_DISRUPTOR,
	JK2_VIEW_TRIPMINE,
	JK2_VIEW_DETPACK
};

// Outcast CG_RegisterWeapon reads barrelcount from ext_data/weapons.dat.
// CG_AddViewWeapon attaches each piece directly to its matching tag on the hand.
static bool ReadWeaponBarrelCount( assetSet_t &assets, const char *model, int maximum, int &count ) {
	const char		*path = "ext_data/weapons.dat";
	assetReference_t reference;
	idList<byte>	 definition;
	if ( !assets.Find( path, reference ) || !assets.Read( reference, definition, 256u * 1024u ) ) {
		return false;
	}
	definition.Append( 0 );
	idLexer lexer( LEXFL_ALLOWPATHNAMES | LEXFL_NOFATALERRORS );
	if ( !lexer.LoadMemory( reinterpret_cast<const char *>( definition.Ptr( ) ), definition.Num( ) - 1, path ) ) {
		return false;
	}
	idToken token;
	while ( lexer.ReadToken( &token ) ) {
		if ( token != "{" ) {
			continue;
		}
		idStr weaponModel;
		int	  barrels = 0;
		while ( lexer.ReadToken( &token ) && token != "}" ) {
			if ( token.Icmp( "weaponmodel" ) == 0 ) {
				if ( !lexer.ReadToken( &token ) ) {
					return false;
				}
				weaponModel = token;
			} else if ( token.Icmp( "barrelcount" ) == 0 ) {
				barrels = lexer.ParseInt( );
			}
		}
		if ( weaponModel.Icmp( model ) == 0 ) {
			count = barrels;
			return token == "}" && !lexer.HadError( ) && count >= 0 && count <= maximum;
		}
	}
	return false;
}

static bool ExportJK2TaggedWeaponView( const char *base, jk2WeaponView_t profile, idList<idStr> *bundle = NULL ) {
	struct weaponViewSource_t {
		const char *stem;
		const char *model;
		const char *hand;
		int			surfaceCount;
	};

	const weaponViewSource_t sources[] = {
		{ "bryar_view", "models/weapons2/briar_pistol/briar_pistol.md3",
		  "models/weapons2/briar_pistol/briar_pistol_hand.md3", 1 },
		{ "e11_view", "models/weapons2/blaster_r/blaster.md3", "models/weapons2/blaster_r/blaster_hand.md3", 5 },
		{ "baton_view", "models/weapons2/stun_baton/baton.md3", "models/weapons2/stun_baton/baton_hand.md3", 1 },
		{ "repeater_view", "models/weapons2/heavy_repeater/heavy_repeater.md3",
		  "models/weapons2/heavy_repeater/heavy_repeater_hand.md3", 1 },
		{ "flechette_view", "models/weapons2/golan_arms/golan_arms.md3",
		  "models/weapons2/golan_arms/golan_arms_hand.md3", 3 },
		{ "rocket_view", "models/weapons2/merr_sonn/merr_sonn.md3", "models/weapons2/merr_sonn/merr_sonn_hand.md3", 2 },
		{ "demp2_view", "models/weapons2/demp2/demp2.md3", "models/weapons2/demp2/demp2_hand.md3", 7 },
		{ "thermal_view", "models/weapons2/thermal/thermal.md3", "models/weapons2/thermal/thermal_hand.md3", 2 },
		{ "bowcaster_view", "models/weapons2/bowcaster/bowcaster.md3", "models/weapons2/bowcaster/bowcaster_hand.md3",
		  2 },
		{ "disruptor_view", "models/weapons2/disruptor/disruptor.md3", "models/weapons2/disruptor/disruptor_hand.md3",
		  3 },
		{ "tripmine_view", "models/weapons2/laser_trap/laser_trap.md3",
		  "models/weapons2/laser_trap/laser_trap_hand.md3", 5 },
		{ "detpack_view", "models/weapons2/detpack/det_pack.md3", "models/weapons2/detpack/det_pack_hand.md3", 3 } };
	const weaponViewSource_t &source   = sources[ profile ];
	const char				 *stem	   = source.stem;
	const idStr				  meshPath = va( "models/jk2/%s.md5mesh", stem );
	const idStr defPath	 = va( "def/%s.def", stem );

	struct clip_t {
		idStr		path;
		int			first;
		int			count;
	};

	// The Raven torso-to-weapon mapping uses frame 0 for ready, frames 1Ã¢â‚¬â€œ6
	// for firing, 6Ã¢â‚¬â€œ10 for dropping and 11Ã¢â‚¬â€œ14 for raising.
	const clip_t clips[]   = { { va( "models/jk2/%s_idle.md5anim", stem ), 0, 1 },
							   { va( "models/jk2/%s_fire.md5anim", stem ), 1, 6 },
							   { va( "models/jk2/%s_putaway.md5anim", stem ), 6, 5 },
							   { va( "models/jk2/%s_raise.md5anim", stem ), 11, 4 } };
	const idStr outputs[] = { meshPath, clips[ 0 ].path, clips[ 1 ].path, clips[ 2 ].path, clips[ 3 ].path, defPath };
	for ( const idStr &output : outputs ) {
		if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: tagged weapon view asset already exists: %s", output.c_str( ) );
			return false;
		}
	}
	assetSet_t	  assets;
	bspSettings_t limits;
	if ( !OpenSources( base, assets, limits ) || assets.MemoryBytes( ) >= limits.memoryLimit ||
		 assets.Diagnostic( ).references > limits.maximumReferences ) {
		common->Warning( "jkxQ3Convert: cannot open bounded tagged weapon view source assets" );
		return false;
	}
	limits.memoryLimit -= size_t( assets.MemoryBytes( ) );
	limits.maximumReferences -= assets.Diagnostic( ).references;
	assetReference_t	  reference;
	idList<unsigned char> bytes;
	idList<surfaceMesh_t> meshes;
	idList<md3TagPose_t>  flash;
	idList<md3TagPose_t>  weapon;
	if ( !assets.Find( source.model, reference ) || !assets.Read( reference, bytes, 128u * 1024u ) ||
		 !ReadStaticMd3( bytes.Ptr( ), bytes.Num( ), limits, meshes ) || meshes.Num( ) != source.surfaceCount ||
		 !ReadMd3TagTrack( bytes.Ptr( ), bytes.Num( ), "tag_flash", false, limits, flash ) || flash.Num( ) != 1 ||
		 !assets.Find( source.hand, reference ) || !assets.Read( reference, bytes, 128u * 1024u ) ||
		 !ReadMd3TagTrack( bytes.Ptr( ), bytes.Num( ), "tag_weapon", true, limits, weapon ) || weapon.Num( ) != 15 ) {
		common->Warning( "jkxQ3Convert: invalid tagged weapon mesh, muzzle tag or 15-frame hand track" );
		return false;
	}
	static const char *const joints[] = { "tag_barrel", "tag_barrel2", "tag_barrel3" };
	constexpr int			 maxParts = sizeof( joints ) / sizeof( joints[ 0 ] );
	int						 partCount;
	if ( !ReadWeaponBarrelCount( assets, source.model, maxParts, partCount ) ) {
		common->Warning( "jkxQ3Convert: invalid or missing weapon definition for '%s'", source.model );
		return false;
	}
	idList<md3TagPose_t> partPoses[ maxParts ];
	md3WeaponPart_t		 parts[ maxParts ];
	for ( int part = 0; part < partCount; ++part ) {
		if ( !ReadMd3TagTrack( bytes.Ptr( ), bytes.Num( ), joints[ part ], true, limits, partPoses[ part ] ) ||
			 partPoses[ part ].Num( ) != weapon.Num( ) ) {
			common->Warning( "jkxQ3Convert: missing or invalid hand track '%s' in '%s'", joints[ part ], source.hand );
			return false;
		}
		parts[ part ] = { joints[ part ], partPoses[ part ].Ptr( ) };
	}
	for ( int part = 0; part < partCount; ++part ) {
		idStr model = source.model;
		model.StripFileExtension( );
		model += part == 0 ? "_barrel.md3" : va( "_barrel%d.md3", part + 1 );
		idList<surfaceMesh_t> partMesh;
		if ( !assets.Find( model, reference ) || !assets.Read( reference, bytes, 128u * 1024u ) ||
			 !ReadStaticMd3( bytes.Ptr( ), bytes.Num( ), limits, partMesh ) || partMesh.Num( ) != 1 ) {
			common->Warning( "jkxQ3Convert: invalid view weapon part '%s'", model.c_str( ) );
			return false;
		}
		meshes.Append( partMesh[ 0 ] );
	}
	uint64_t held = uint64_t( meshes.NumAllocated( ) ) * sizeof( surfaceMesh_t ) + uint64_t( bytes.NumAllocated( ) ) +
					uint64_t( flash.NumAllocated( ) + weapon.NumAllocated( ) ) * sizeof( md3TagPose_t );
	for ( int part = 0; part < partCount; ++part ) {
		held += uint64_t( partPoses[ part ].NumAllocated( ) ) * sizeof( md3TagPose_t );
	}
	for ( int i = 0; i < meshes.Num( ); ++i ) {
		const surfaceMesh_t &mesh = meshes[ i ];
		held += uint64_t( mesh.vertices.NumAllocated( ) ) * sizeof( meshVertex_t ) +
				uint64_t( mesh.indices.NumAllocated( ) ) * sizeof( int );
	}
	uint64_t			 work = limits.maximumReferences;
	// Retail view images can exceed 1 MiB individually (for example laser_trap.tga).
	// Keep aggregate image/declaration output bounded and charge it to the memory limit below.
	uint64_t			 outputBudget = 4u * 1024u * 1024u;
	idList<idStr>		 native;
	idList<const char *> materials;
	idList<idStr>		 owned;
	idFile_Memory		 generated;
	bool success = held + outputBudget <= limits.memoryLimit &&
				   BindStaticMd3Materials( assets, meshes, stem, held, native, materials, owned, work, outputBudget,
										   NULL, true ) &&
				   materials.Num( ) == meshes.Num( ) &&
				   WriteMd5TaggedWeaponMesh( generated, meshes.Ptr( ), meshes.Num( ), materials.Ptr( ), weapon[ 0 ],
											 flash[ 0 ], limits, parts, partCount ) &&
				   PublishGeneratedFile( meshPath, generated.GetDataPtr( ), generated.Length( ) );
	if ( success ) {
		owned.Append( meshPath );
	}
	for ( const clip_t &clip : clips ) {
		if ( !success ) {
			break;
		}
		generated.Clear( false );
		for ( int part = 0; part < partCount; ++part ) {
			parts[ part ].poses = partPoses[ part ].Ptr( ) + clip.first;
		}
		success = WriteMd5TaggedWeaponAnim( generated, meshes.Ptr( ), meshes.Num( ), weapon.Ptr( ) + clip.first,
											clip.count, flash[ 0 ], 20, limits, parts, partCount ) &&
				  PublishGeneratedFile( clip.path, generated.GetDataPtr( ), generated.Length( ) );
		if ( success ) {
			owned.Append( clip.path );
		}
	}
	idStr definition = va( "model %s_model\n{\nmesh %s\n", stem, meshPath.c_str( ) );
	definition += va( "anim idle %s\nanim fire %s\nanim altfire %s\nanim putaway %s\nanim raise %s\n}\n",
					  clips[ 0 ].path.c_str( ), clips[ 1 ].path.c_str( ), clips[ 1 ].path.c_str( ),
					  clips[ 2 ].path.c_str( ), clips[ 3 ].path.c_str( ) );
	if ( success && PublishGeneratedFile( defPath, definition.c_str( ), definition.Length( ) ) ) {
		if ( bundle != NULL ) {
			for ( int index = 0; index < owned.Num( ); ++index ) {
				bundle->Append( owned[ index ] );
			}
			bundle->Append( defPath );
		}
		common->Printf(
			"jkxQ3Convert: exported %s mesh, 15 retail hand poses, tag_flash and %d independently animated pieces\n",
			stem, partCount );
		return true;
	}
	for ( int index = owned.Num( ) - 1; index >= 0; --index ) {
		if ( !fileSystem->RemoveFileChecked( owned[ index ].c_str( ) ) ) {
			common->Warning( "jkxQ3Convert: cannot remove failed tagged weapon view asset '%s'",
							 owned[ index ].c_str( ) );
		}
	}
	common->Warning( "jkxQ3Convert: tagged weapon view export failed" );
	return false;
}

static bool BindSkeletalMaterials( assetSet_t &assets, const glmView_t &mesh, const char *skinMember, const char *stem,
								   uint64_t held, idList<idStr> &native, idList<const char *> &materials,
								   idList<idStr> &owned, bool actorFill, const char *hiddenSurface,
								   const char *entityModeShader ) {
	assetReference_t		 reference;
	idList<unsigned char>	 skinBytes;
	idList<ravenSkinEntry_t> skin;
	shaderLibrary_t			 library;
	if ( strcmp( skinMember, "-" ) != 0 &&
		 ( !assets.Find( skinMember, reference ) || !assets.Read( reference, skinBytes, 1024 * 1024 ) ||
		   !ReadRavenSkin( skinBytes.Ptr( ), skinBytes.Num( ), skin ) ) ) {
		common->Warning( "jkxQ3Convert: invalid skeletal skin '%s'", skinMember );
		return false;
	}
	if ( !library.Open( assets ) ) {
		common->Warning( "jkxQ3Convert: invalid skeletal shader library" );
		return false;
	}
	const shaderView_t			implicitSource;
	const idList<unsigned char> implicitBytes;
	const uint64_t				budget = bspSettings_t( ).maximumReferences;
	if ( library.Diagnostic( ).references > budget ) {
		return false;
	}
	uint64_t work	   = budget - library.Diagnostic( ).references;
	uint64_t output	   = 512u * 1024u * 1024u;
	uint64_t imageWork = output;
	held += skinBytes.NumAllocated( ) + uint64_t( skin.NumAllocated( ) ) * sizeof( ravenSkinEntry_t );
	native.SetNum( mesh.SurfaceCount( ) );
	materials.SetNum( mesh.SurfaceCount( ) );
	idList<idStr> sourceNames;
	sourceNames.SetNum( mesh.SurfaceCount( ) );
	for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
		glmSurface_t surface;
		if ( !mesh.ReadSurface( i, surface ) ) {
			return false;
		}
		materials[ i ] = NULL;
		if ( hiddenSurface != NULL && idStr::Icmp( surface.name, hiddenSurface ) == 0 ) {
			continue;
		}
		const char *shader = RavenSurfaceShader( surface, skin );
		if ( shader == NULL ) {
			continue;
		}
		char normalized[ 512 ];
		if ( !archiveView_t::Normalize( shader, normalized ) ) {
			return false;
		}
		int						   definitionIndex	  = library.FindModelShader( normalized );
		const libraryDefinition_t *authoredDefinition = library.Definition( definitionIndex );
		idStr					   authoredName = authoredDefinition != NULL ? authoredDefinition->name : normalized;
		if ( authoredName.Icmp( "models/map_objects/imp_mine/turret_chair" ) == 0 ||
			 authoredName.Icmp( "models/map_objects/imp_mine/turret_chair.tga" ) == 0 ) {
			authoredName	= "models/map_objects/imp_mine/turret_chair_on";
			definitionIndex = library.Find( authoredName );
			if ( definitionIndex < 0 ) {
				common->Warning( "jkxQ3Convert: missing active mounted chair shader '%s'", authoredName.c_str( ) );
				return false;
			}
		}
		if ( entityModeShader != NULL && definitionIndex < 0 && idStr::CheckExtension( normalized, ".tga" ) ) {
			idStr withoutExtension = normalized;
			withoutExtension.StripFileExtension( );
			if ( withoutExtension.Icmp( entityModeShader ) == 0 ) {
				definitionIndex = library.Find( withoutExtension );
				authoredName	= withoutExtension;
			}
		}
		const bool entityModeFrames = entityModeShader != NULL && authoredName.Icmp( entityModeShader ) == 0;
		if ( entityModeFrames && definitionIndex < 0 ) {
			common->Warning( "jkxQ3Convert: missing entity-controlled shader '%s'", authoredName.c_str( ) );
			return false;
		}
		sourceNames[ i ] = authoredName;
		int shared		 = 0;
		while ( shared < i && sourceNames[ shared ].Icmp( authoredName ) != 0 ) {
			++shared;
		}
		if ( shared < i ) {
			materials[ i ] = materials[ shared ];
			continue;
		}
		const idStr				   materialStem = idStr( stem ) + "_skin_" + va( "%d", i );
		const libraryDefinition_t *definition	= library.Definition( definitionIndex );
		const libraryFile_t		  *source		= definition != NULL ? library.File( definition->file ) : NULL;
		const uint64_t			   extra = source == NULL ? library.MemoryBytes( )
														  : library.MemoryBytes( ) - source->view.MemoryBytes( ) -
																uint64_t( source->bytes.NumAllocated( ) );
		if ( !ExportMaterial(
				 assets, source != NULL ? source->view : implicitSource, source != NULL ? source->bytes : implicitBytes,
				 definition != NULL ? definition->shader : -1, held + extra, materialStem, native[ i ], owned, work,
				 output, imageWork, source == NULL ? normalized : NULL, NULL, actorFill, NULL, entityModeFrames ) ) {
			common->Warning( "jkxQ3Convert: failed skeletal shader '%s' on '%s'", normalized, surface.name );
			return false;
		}
		materials[ i ] = native[ i ].c_str( );
	}
	return true;
}

static void InspectSkeletalTags( const glmView_t &mesh, const glaView_t &skeleton ) {
	int rigidTags		= 0;
	int unsupportedTags = 0;
	for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
		glmSurface_t surface;
		if ( !mesh.ReadSurface( i, surface ) ) {
			common->Warning( "jkxQ3Convert: unable to read skeletal surface %d", i );
			return;
		}
		if ( ( surface.flags & 1u ) == 0 ) {
			continue;
		}
		ravenRigidTag_t tag;
		glaBone_t		bone;
		if ( !ReadRavenRigidTag( mesh, skeleton, i, tag ) || !skeleton.ReadBone( tag.bone, bone ) ) {
			common->Warning( "jkxQ3Convert: unsupported Raven tag '%s' (surface %d)", surface.name, i );
			++unsupportedTags;
			continue;
		}
		common->Printf( "jkxQ3Convert: Raven tag '%s' surface %d bone %d '%s' origin (%.9g %.9g %.9g) "
						"axes (%.9g %.9g %.9g) (%.9g %.9g %.9g) (%.9g %.9g %.9g)\n",
						surface.name, i, tag.bone, bone.name, tag.origin[ 0 ], tag.origin[ 1 ], tag.origin[ 2 ],
						tag.axis[ 0 ][ 0 ], tag.axis[ 0 ][ 1 ], tag.axis[ 0 ][ 2 ], tag.axis[ 1 ][ 0 ],
						tag.axis[ 1 ][ 1 ], tag.axis[ 1 ][ 2 ], tag.axis[ 2 ][ 0 ], tag.axis[ 2 ][ 1 ],
						tag.axis[ 2 ][ 2 ] );
		++rigidTags;
	}
	common->Printf( "jkxQ3Convert: %d rigid Raven tags, %d unsupported (%d bones, %d frames)\n", rigidTags,
					unsupportedTags, skeleton.BoneCount( ), skeleton.FrameCount( ) );
}

struct skeletalAttachment_t {
	const char *tagName;
	idStr		joint;
	idVec3		offset;
	idAngles	angles;
};

static bool ReadSkeletalAttachment( const glmView_t &mesh, const glaView_t &skeleton,
									skeletalAttachment_t &attachment ) {
	for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
		glmSurface_t surface;
		if ( !mesh.ReadSurface( i, surface ) ) {
			return false;
		}
		if ( idStr::Icmp( surface.name, attachment.tagName ) != 0 ) {
			continue;
		}
		ravenRigidTag_t tag;
		glaBone_t		bone;
		if ( !ReadRavenRigidTag( mesh, skeleton, i, tag ) || !skeleton.ReadBone( tag.bone, bone ) ) {
			return false;
		}
		idVec3 first;
		idVec3 second;
		idVec3 third;
		// Use the full Ghoul2 tag basis and undo the converted child's +90 degree Z rotation.
		for ( int j = 0; j < 3; ++j ) {
			attachment.offset[ j ] = float( tag.origin[ j ] );
			first[ j ]	= -float( tag.axis[ 1 ][ j ] );
			second[ j ]			   = float( tag.axis[ 0 ][ j ] );
			third[ j ]			   = float( tag.axis[ 2 ][ j ] );
		}
		attachment.joint  = bone.name;
		attachment.angles = idMat3( first, second, third ).ToAngles( );
		return true;
	}
	return false;
}

// A rigid GLM uses Raven's identity skeleton. Export its original bind pose
// for native entities which do not own an animator.
static bool WriteRigidGlm( idFile &file, const glmView_t &mesh, const char *const *materials ) {
	if ( mesh.BoneCount( ) != 1 || materials == NULL ) {
		return false;
	}
	idList<surfaceMesh_t> meshes;
	idList<const char *>  names;
	bspSettings_t		  limits;
	uint64_t			  memory = 0;
	for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
		if ( materials[ i ] == NULL ) {
			continue;
		}
		glmSurface_t surface;
		if ( !mesh.ReadSurface( i, surface ) ) {
			return false;
		}
		const uint64_t indices = uint64_t( surface.triangles ) * 3;
		memory +=
			sizeof( surfaceMesh_t ) + uint64_t( surface.vertices ) * sizeof( meshVertex_t ) + indices * sizeof( int );
		if ( memory > limits.memoryLimit || indices > idMath::INT_MAX ) {
			return false;
		}
		surfaceMesh_t &output = meshes.Alloc( );
		output.vertices.SetNum( surface.vertices );
		output.indices.SetNum( static_cast<int>( indices ) );
		for ( int j = 0; j < surface.vertices; ++j ) {
			glmVertex_t source;
			if ( !mesh.ReadVertex( i, j, source ) ) {
				return false;
			}
			meshVertex_t &vertex = output.vertices[ j ];
			vertex				 = meshVertex_t( );
			vertex.xyz[ 0 ]		 = -source.position[ 1 ];
			vertex.xyz[ 1 ]		 = source.position[ 0 ];
			vertex.xyz[ 2 ]		 = source.position[ 2 ];
			vertex.normal[ 0 ]	 = -source.normal[ 1 ];
			vertex.normal[ 1 ]	 = source.normal[ 0 ];
			vertex.normal[ 2 ]	 = source.normal[ 2 ];
			vertex.st[ 0 ]		 = source.uv[ 0 ];
			vertex.st[ 1 ]		 = source.uv[ 1 ];
			for ( int channel = 0; channel < 4; ++channel ) {
				vertex.color[ 0 ][ channel ] = 1.0f;
			}
		}
		for ( int j = 0; j < surface.triangles; ++j ) {
			uint32_t triangle[ 3 ];
			if ( !mesh.ReadTriangle( i, j, triangle ) ) {
				return false;
			}
			for ( int k = 0; k < 3; ++k ) {
				output.indices[ j * 3 + k ] = static_cast<int>( triangle[ k ] );
			}
		}
		output.renderable = true;
		output.valid	  = true;
		names.Append( materials[ i ] );
	}
	lwoSettings_t settings;
	settings.geometry.limits   = limits;
	settings.materialNames	   = names.Ptr( );
	settings.materialNameCount = names.Num( );
	lwoReport_t report;
	return WriteLwoStaticMeshes( meshes, file, settings, report );
}

static bool ExportNpcAnimationLibrary( assetSet_t &assets, const glmView_t &mesh, const glaView_t &skeleton,
									   const idList<unsigned char> &skeletonBytes, const char *skeletonMember,
									   const char *stem, bool anatomicalHumanoid ) {
	idStr config = skeletonMember;
	config.StripFilename( );
	config += "/animation.cfg";
	assetReference_t		 reference;
	idList<unsigned char>	 bytes;
	idList<ravenNamedClip_t> clips;
	idStr					 invalidClip;
	if ( !assets.Find( config, reference ) || !assets.Read( reference, bytes, 1024 * 1024 ) ||
		 !ReadRavenAnimationTable( bytes.Ptr( ), bytes.Num( ), skeleton.FrameCount( ), clips, invalidClip ) ) {
		common->Warning( "jkxQ3Convert: NPC %s could not read animation table %s (clip %s)", stem, config.c_str( ),
						 invalidClip.c_str( ) );
		return false;
	}

	const int radius = Md5AnimationRadiusClass( mesh, skeleton );
	if ( radius == 0 ) {
		common->Warning( "jkxQ3Convert: invalid shared animation bounds for %s", stem );
		return false;
	}
	char skeletonHash[ 65 ];
	char tableHash[ 65 ];
	HashSourceBytes( skeletonBytes, skeletonHash );
	HashSourceBytes( bytes, tableHash );
	const idStr library =
		va( "models/jk2/anims/v2_%.20s_%.20s_%d_%d", skeletonHash, tableHash, int( anatomicalHumanoid ), radius );
	const idStr index	  = library + "/clips";
	idStr		inventory = va( "version 1\nsource \"%s\"\n", config.c_str( ) );
	int			exported  = 0;
	int			unused	  = 0;
	for ( int i = 0; i < clips.Num( ); ++i ) {
		const ravenNamedClip_t &entry = clips[ i ];
		const ravenClip_t	   &clip  = entry.clip;
		if ( clip.count == 0 ) {
			inventory += va( "unused \"%s\"\n", entry.name.c_str( ) );
			++unused;
			continue;
		}
		// Aliases with identical source ranges and timing share one file.
		const idStr path =
			library + va( "/%d_%d_%d_%d.md5anim", clip.first, clip.count, clip.frameRate, clip.loopFrames );
		if ( fileSystem->ReadFile( path, NULL ) <= 0 ) {
			idFile_Memory payload;
			if ( !WriteMd5Anim( payload, mesh, skeleton, clip.first, clip.count, clip.frameRate, bspSettings_t( ), 0.0f,
								anatomicalHumanoid, radius ) ||
				 !PublishGeneratedFile( path, payload.GetDataPtr( ), payload.Length( ) ) ) {
				common->Warning( "jkxQ3Convert: NPC %s failed clip %s in %s", stem, entry.name.c_str( ),
								 config.c_str( ) );
				return false;
			}
		}
		inventory += va( "clip \"%s\" \"%s\" %d %d %d %d\n", entry.name.c_str( ), path.c_str( ), clip.first, clip.count,
						 clip.loopFrames, clip.frameRate );
		++exported;
	}
	if ( exported == 0 || !PublishGeneratedFile( index, inventory.c_str( ), inventory.Length( ) ) ) {
		return false;
	}
	const idStr actor	= outputNamespace.Assets( "models" ) + stem + ".q3anims";
	const idStr binding = va( "\"%s\"\n", index.c_str( ) );
	if ( !PublishGeneratedFile( actor, binding.c_str( ), binding.Length( ) ) ) {
		return false;
	}
	common->Printf( "jkxQ3Convert: NPC %s animation coverage %d/%d (%d unused slots), %s\n", stem, exported,
					clips.Num( ) - unused, unused, config.c_str( ) );
	return true;
}

// A NULL stem requests read-only tag inspection using the same input checks.
static void ExportSkeletal( const char *base, const char *meshMember, const char *skeletonMember, const char *stem,
							const int *clip = NULL, const char *clipName = NULL, const char *skinMember = NULL,
							float rootSpeed = 0.0f, bool actorFill = false, idList<idStr> *bundle = NULL,
							skeletalAttachment_t *attachment = NULL, const char *hiddenSurface = NULL,
							const char *entityModeShader = NULL, int attachmentCount = 1, bool rigidModel = false,
							idVec3 *weaponMuzzle = NULL, bool anatomicalHumanoid = false, bool libraryOnly = false ) {
	if ( stem != NULL && !idGameDirPolicy::IsPortableSegment( stem ) ) {
		common->Warning( "jkxQ3Convert: invalid skeletal output stem" );
		return;
	}
	assetSet_t			  assets;
	assetReference_t	  meshReference;
	assetReference_t	  skeletonReference;
	idList<unsigned char> meshBytes;
	idList<unsigned char> skeletonBytes;
	const int			  maximumInput = 64 * 1024 * 1024;
	const bool			  useDefault   = idStr::Cmp( skeletonMember, "*default" ) == 0;
	if ( rigidModel && ( !useDefault || clip != NULL || clipName != NULL ) ) {
		common->Warning( "jkxQ3Convert: a rigid GLM requires the default skeleton and no clip" );
		return;
	}
	if ( useDefault && clipName != NULL ) {
		common->Warning( "jkxQ3Convert: the built-in GLM skeleton has no named animation clips" );
		return;
	}
	if ( !OpenSources( base, assets ) || !assets.Find( meshMember, meshReference ) ||
		 !assets.Read( meshReference, meshBytes, maximumInput ) ||
		 ( !useDefault && ( !assets.Find( skeletonMember, skeletonReference ) ||
							!assets.Read( skeletonReference, skeletonBytes, maximumInput ) ) ) ) {
		common->Warning( "jkxQ3Convert: could not read the GLM and GLA inputs" );
		return;
	}
	glaView_t skeleton;
	glmView_t mesh;
	const bool validSkeleton =
		useDefault ? skeleton.OpenDefault( ) : skeleton.Open( skeletonBytes.Ptr( ), skeletonBytes.Num( ) );
	if ( !validSkeleton || !mesh.Open( meshBytes.Ptr( ), meshBytes.Num( ), skeleton ) ) {
		common->Warning( "jkxQ3Convert: invalid GLM mesh or mismatched GLM/GLA skeleton" );
		return;
	}
	if ( !useDefault ) {
		char		expected[ 512 ];
		const idStr animation = idStr( mesh.AnimationPath( ) ) + ".gla";
		if ( !archiveView_t::Normalize( animation, expected ) ||
			 idStr::Icmp( expected, skeletonReference.name ) != 0 ) {
			common->Warning( "jkxQ3Convert: GLM references '%s', supplied GLA is '%s'", animation.c_str( ),
							 skeletonReference.name );
			return;
		}
	}
	if ( attachment != NULL ) {
		for ( int i = 0; i < attachmentCount; ++i ) {
			if ( !ReadSkeletalAttachment( mesh, skeleton, attachment[ i ] ) ) {
				common->Warning( "jkxQ3Convert: invalid attachment '%s' in '%s'", attachment[ i ].tagName, meshMember );
				return;
			}
		}
	}
	if ( weaponMuzzle != NULL ) {
		bool found = false;
		for ( int i = 0; useDefault && i < mesh.SurfaceCount( ); ++i ) {
			glmSurface_t surface;
			if ( !mesh.ReadSurface( i, surface ) ) {
				return;
			}
			if ( idStr::Icmp( surface.name, "*flash" ) != 0 ) {
				continue;
			}
			ravenRigidTag_t tag;
			if ( found || !ReadRavenRigidTag( mesh, skeleton, i, tag ) ) {
				common->Warning( "jkxQ3Convert: invalid or duplicate held weapon muzzle in '%s'", meshMember );
				return;
			}
			// The SDK MD5 mesh applies +90 degrees around source Z.
			weaponMuzzle->Set( -float( tag.origin[ 1 ] ), float( tag.origin[ 0 ] ), float( tag.origin[ 2 ] ) );
			found = true;
		}
		if ( !found ) {
			common->Warning( "jkxQ3Convert: held weapon has no rigid muzzle in '%s'", meshMember );
			return;
		}
	}
	if ( stem == NULL ) {
		if ( attachment == NULL ) {
			InspectSkeletalTags( mesh, skeleton );
		}
		return;
	}
	assetReference_t jk2Reference;
	const bool		 actorLibrary = !useDefault && clip == NULL && clipName == NULL &&
									idStr::Icmpn( meshMember, "models/players/", 15 ) == 0 &&
									( libraryOnly || assets.Find( "maps/kejim_post.bsp", jk2Reference ) );
	if ( libraryOnly ) {
		if ( !actorLibrary || !ExportNpcAnimationLibrary( assets, mesh, skeleton, skeletonBytes, skeletonReference.name,
														  stem, anatomicalHumanoid ) ) {
			common->Warning( "jkxQ3Convert: NPC animation library is incomplete for %s", stem );
		}
		return;
	}
	int namedRange[ 3 ];
	if ( clipName != NULL ) {
		idStr config = skeletonReference.name;
		config.StripFilename( );
		config += "/animation.cfg";
		assetReference_t	  reference;
		idList<unsigned char> bytes;
		ravenClip_t			  authored;
		if ( !assets.Find( config, reference ) || !assets.Read( reference, bytes, 1024 * 1024 ) ||
			 !ReadRavenClip( bytes.Ptr( ), bytes.Num( ), clipName, skeleton.FrameCount( ), authored ) ) {
			common->Warning( "jkxQ3Convert: missing or invalid clip '%s' in '%s'", clipName, config.c_str( ) );
			return;
		}
		namedRange[ 0 ] = authored.first;
		namedRange[ 1 ] = authored.count;
		namedRange[ 2 ] = authored.frameRate;
		clip			= namedRange;
		common->Printf( "jkxQ3Convert: Raven clip %s: first %d, count %d, loop %d, source rate %d\n", clipName,
						authored.first, authored.count, authored.loopFrames, authored.frameRate );
	}
	const idStr output	= outputNamespace.Assets( "models" ) + stem +
						  ( rigidModel ? ".lwo" : ( clip != NULL ? ".md5anim" : ".md5mesh" ) );
	const idStr pending = output + ".pending";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: skeletal output already exists: %s", output.c_str( ) );
		return;
	}
	idList<idStr>		 owned;
	idList<idStr>		 nativeMaterials;
	idList<const char *> materials;
	const uint64_t		 held = uint64_t( meshBytes.NumAllocated( ) ) + skeletonBytes.NumAllocated( );
	const bool			 bound =
		skinMember == NULL || BindSkeletalMaterials( assets, mesh, skinMember, stem, held, nativeMaterials, materials,
													 owned, actorFill, hiddenSurface, entityModeShader );
	bool	   written = false;
	if ( bound ) {
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		if ( static_cast<idFile *>( file ) != NULL ) {
			if ( rigidModel ) {
				written = WriteRigidGlm( *file, mesh, materials.Ptr( ) );
			} else if ( clip != NULL ) {
				written = WriteMd5Anim( *file, mesh, skeleton, clip[ 0 ], clip[ 1 ], clip[ 2 ], bspSettings_t( ),
										rootSpeed, anatomicalHumanoid );
			} else {
				written = WriteMd5Mesh( *file, mesh, skeleton, bspSettings_t( ), materials.Ptr( ), anatomicalHumanoid );
			}
			written = written && file->Sync( );
		}
	}
	if ( written && actorLibrary ) {
		written = ExportNpcAnimationLibrary( assets, mesh, skeleton, skeletonBytes, skeletonReference.name, stem,
											 anatomicalHumanoid );
	}
	if ( !written || !fileSystem->PromoteFile( pending, output ) ) {
		if ( bound ) {
			fileSystem->RemoveFileChecked( pending );
		}
		for ( int i = 0; i < owned.Num( ); ++i ) {
			fileSystem->RemoveFileChecked( owned[ i ] );
		}
		common->Warning( "jkxQ3Convert: skeletal model export failed" );
		return;
	}
	if ( bundle != NULL ) {
		for ( int i = 0; i < owned.Num( ); ++i ) {
			bundle->Append( owned[ i ] );
		}
		bundle->Append( output );
	}
	if ( rigidModel ) {
		common->Printf( "jkxQ3Convert: wrote rigid GLM as native LWO %s\n", output.c_str( ) );
	} else if ( clip != NULL ) {
		common->Printf( "jkxQ3Convert: wrote native MD5 animation %s (%d frames at %d fps)\n", output.c_str( ),
						clip[ 1 ], ( clip[ 2 ] < 0 ? -clip[ 2 ] : clip[ 2 ] ) );
	} else if ( skinMember != NULL && strcmp( skinMember, "-" ) == 0 ) {
		common->Printf( "jkxQ3Convert: wrote native MD5 mesh %s with bound embedded Raven shaders\n", output.c_str( ) );
	} else if ( skinMember != NULL ) {
		common->Printf( "jkxQ3Convert: wrote native MD5 mesh %s with bound Raven skin %s\n", output.c_str( ),
						skinMember );
	} else {
		common->Printf( "jkxQ3Convert: wrote native MD5 mesh %s; source material names retained\n", output.c_str( ) );
	}
}

static const char *const jk2FaceClips[] = { "FACE_TALK1", "FACE_TALK2", "FACE_TALK3", "FACE_TALK4", "FACE_DEAD" };

static idStr JK2FaceClipStem( const char *pose, bool anatomical ) {
	idStr stem = idStr( anatomical ? "anatomical_" : "" ) + pose;
	stem.ToLower( );
	return stem;
}

// All enabled models use the same validated retail _humanoid skeleton.
static void AppendJK2ActorChannels( idStr &definition, bool anatomical = false ) {
	bool hasFaceClips = true;
	for ( const char *pose : jk2FaceClips ) {
		const idStr animation = "models/jk2/" + JK2FaceClipStem( pose, anatomical ) + ".md5anim";
		if ( fileSystem->ReadFile( animation, NULL ) <= 0 ) {
			hasFaceClips = false;
			break;
		}
	}
	// Retail drives Motion with lower_lumbar; it is the spine compensation reference.
	if ( !hasFaceClips ) {
		definition += "channel torso ( *lower_lumbar *Motion )\nchannel legs ( *origin -*lower_lumbar -*Motion )\n";
		return;
	}
	// The native decl assigns each joint to its first channel, including descendants.
	definition +=
		"channel torso ( *lower_lumbar *Motion -*face )\nchannel legs ( *origin -*lower_lumbar -*Motion -*face )\n";
	definition += "channel head ( *face )\n";
	for ( const char *pose : jk2FaceClips ) {
		const idStr stem = JK2FaceClipStem( pose, anatomical );
		definition += va( "anim %s models/jk2/%s.md5anim\n", pose, stem.c_str( ) );
	}
}

static void ExportJK2FacePoses( const char *base, bool anatomical = false ) {
	const char *const mesh	   = "models/players/kyle/model.glm";
	const char *const skeleton = "models/players/_humanoid/_humanoid.gla";
	idList<idStr>	  owned;
	for ( const char *pose : jk2FaceClips ) {
		const idStr stem   = JK2FaceClipStem( pose, anatomical );
		const int	before = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, stem, NULL, pose, NULL, 0.0f, false, &owned, NULL, NULL, NULL, 1, false,
						NULL, anatomical );
		if ( owned.Num( ) != before + 1 ) {
			for ( int index = owned.Num( ) - 1; index >= 0; --index ) {
				fileSystem->RemoveFileChecked( owned[ index ] );
			}
			common->Warning( "jkxQ3Convert: facial pose export failed for '%s'", pose );
			return;
		}
	}
	common->Printf( "jkxQ3Convert: exported the five authored JK2 facial poses\n" );
}

static void ExportJK2BridgeActors( const char *base ) {
	static const char *const janClips[]	  = { "CONSOLE1",		  "CONSOLE2_PARTIAL",
											  "HEADNOD",		  "HEADTILTLSTART",
											  "HEADTILTLSTOP",	  "SIT",
											  "TALKL1",			  "TALKL1MIDTOSTART",
											  "TALKL1MIDTOSTOP",  "TALKL1START",
											  "TALKL1STARTTOMID", "TALKL1STOP",
											  "TALKL1STOPTOMID",  NULL };
	static const char *const kyleClips[]  = { "CONSOLE1",	 "HEADSHAKE",		 "HEADTILTRSTART",	 "HEADTILTRSTOP",
											  "SIT",		 "TALKR1",			 "TALKR1MIDTOSTART", "TALKR1MIDTOSTOP",
											  "TALKR1START", "TALKR1STARTTOMID", "TALKR1STOP",		 "TALKR1STOPTOMID",
											  NULL };
	static const char *const actorNames[] = { "jan", "kyle" };
	static const char *const *const actorClips[] = { janClips, kyleClips };
	const char					   *skeleton	 = "models/players/_humanoid/_humanoid.gla";
	const idStr						output		 = "def/cinematic_actors.def";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 bridge actor bundle already exists" );
		return;
	}

	idList<idStr> owned;
	idStr		  definitions;
	bool		  success = true;
	for ( int actor = 0; actor < 2 && success; ++actor ) {
		const idStr stem	   = idStr( "cinematic_" ) + actorNames[ actor ];
		const idStr modelPath  = idStr( "models/players/" ) + actorNames[ actor ];
		const idStr mesh	   = modelPath + "/model.glm";
		const idStr skin	   = modelPath + "/model_default.skin";
		const int	beforeMesh = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, stem, NULL, NULL, skin, 0.0f, true, &owned );
		success = owned.Num( ) > beforeMesh;
		char declaration[ 512 ];
		idStr::snPrintf( declaration, sizeof( declaration ),
						 "model %s_model\n{\nmesh models/jk2/%s.md5mesh\n"
						 "anim idle models/jk2/%s_both_cockpit_sit.md5anim\n",
						 stem.c_str( ), stem.c_str( ), stem.c_str( ) );
		definitions += declaration;
		AppendJK2ActorChannels( definitions );
		for ( int i = 0; actorClips[ actor ][ i ] != NULL && success; ++i ) {
			const idStr clip	 = idStr( "BOTH_COCKPIT_" ) + actorClips[ actor ][ i ];
			idStr		clipStem = stem + "_" + clip;
			clipStem.ToLower( );
			const int beforeClip = owned.Num( );
			ExportSkeletal( base, mesh, skeleton, clipStem, NULL, clip, NULL, 0.0f, false, &owned );
			success = owned.Num( ) > beforeClip;
			idStr::snPrintf( declaration, sizeof( declaration ), "anim %s models/jk2/%s.md5anim\n", clip.c_str( ),
							 clipStem.c_str( ) );
			definitions += declaration;
		}
		idStr::snPrintf( declaration, sizeof( declaration ),
						 "}\nentityDef %s\n{\n\"inherit\" \"jan\"\n\"model\" \"%s_model\"\n"
						 "\"cinematic\" \"1\"\n\"static\" \"1\"\n\"passive\" \"1\"\n\"big_monster\" \"1\"\n"
						 "\"actor_fill_material\" \"1\"\n}\n",
						 stem.c_str( ), stem.c_str( ) );
		definitions += declaration;
	}
	if ( success && PublishGeneratedFile( output, definitions.c_str( ), definitions.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 bridge actors and cockpit clips\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 bridge actor export failed; incomplete owned outputs removed" );
}

static void ExportJK2CinematicHandProps( const char *base ) {
	const idStr output = CINEMATIC_HAND_DEFS;
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 cinematic hand prop bundle already exists" );
		return;
	}

	struct handPropBinding_t {
		const char *actor;
		const char *mesh;
		const char *tag;
		const char *joint;
		const char *hand;
		const char *prop;
		const char *model;
	};

	const handPropBinding_t bindings[] = {
		{ "cinematic2_kyle", "models/players/kyle/model.glm", "*l_hand", "lhand", "left", "comlink",
		  "cinematic_comlink_prop_model" },
		{ "cinematic3_kyle", "models/players/kyle/model.glm", "*r_hand", "rhang_tag_bone", "right", "crystal",
		  "cinematic_crystal_prop_model" },
		{ "cinematic3_mon_mothma", "models/players/monmothma/model.glm", "*r_hand", "rhang_tag_bone", "right",
		  "crystal", "cinematic_crystal_prop_model" },
	};
	const char *const skeleton = "models/players/_humanoid/_humanoid.gla";
	idStr definitions		   = "model cinematic_comlink_prop_model\n{\nmesh models/jk2/cinematic_comlink.md5mesh\n}\n"
								 "model cinematic_crystal_prop_model\n{\nmesh models/jk2/cinematic_crystal.md5mesh\n}\n";
	for ( int i = 0; i < int( sizeof( bindings ) / sizeof( bindings[ 0 ] ) ); ++i ) {
		const handPropBinding_t &binding	= bindings[ i ];
		skeletalAttachment_t	 attachment = { binding.tag, idStr( ), vec3_origin, ang_zero };
		ExportSkeletal( base, binding.mesh, skeleton, NULL, NULL, NULL, NULL, 0.0f, false, NULL, &attachment );
		if ( attachment.joint.Icmp( binding.joint ) != 0 ) {
			common->Warning( "jkxQ3Convert: missing or mismatched Raven hand tag %s on %s", binding.tag, binding.mesh );
			return;
		}
		char declaration[ 1024 ];
		idStr::snPrintf( declaration, sizeof( declaration ),
						 "entityDef %s_with_props\n{\n\"inherit\" \"%s\"\n\"cinematic_hand_props\" \"1\"\n"
						 "\"cinematic_hand_%s_joint\" \"%s\"\n"
						 "\"cinematic_hand_%s_offset\" \"%s\"\n"
						 "\"cinematic_hand_%s_angles\" \"%s\"\n"
						 "\"cinematic_%s_model\" \"%s\"\n}\n",
						 binding.actor, binding.actor, binding.hand, attachment.joint.c_str( ), binding.hand,
						 attachment.offset.ToString( 9 ), binding.hand, attachment.angles.ToString( 9 ), binding.prop,
						 binding.model );
		definitions += declaration;
	}
	idList<idStr> owned;
	ExportSkeletal( base, "models/map_objects/cinematics/comlink.glm", "*default", "cinematic_comlink", NULL, NULL, "-",
					0.0f, false, &owned );
	if ( owned.Num( ) > 0 ) {
		const int previous = owned.Num( );
		ExportSkeletal( base, "models/map_objects/cinematics/crystal.glm", "*default", "cinematic_crystal", NULL, NULL,
						"-", 0.0f, false, &owned );
		if ( owned.Num( ) > previous && PublishGeneratedFile( output, definitions.c_str( ), definitions.Length( ) ) ) {
			common->Printf( "jkxQ3Convert: exported JK2 cinematic hand props and three authored hand bindings\n" );
			return;
		}
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: cinematic hand prop export failed; incomplete owned outputs removed" );
}

static void ExportJK2Cinematic2Actors( const char *base ) {
	static const char *const kyle[]	 = { "STAND5", "TALKCOMM1", "TALKCOMM1START", "TALKCOMM1STOP", "WALK1", NULL };
	static const char *const galak[] = { "STAND5",		 "BUTTON1", "STAND1", "TALKGESTURE11START", "TALKGESTURE11STOP",
										 "TALKGESTURE2", NULL };
	static const char *const imperial[]		 = { "STAND5", "STAND1", "STAND4", "CONSOLE1", "WALK1", NULL };
	static const char *const names[]		 = { "kyle", "galak", "imperial" };
	static const char *const *const clips[]	 = { kyle, galak, imperial };
	const float						walkSpeeds[]	= { 80.0f, 0.0f, 50.0f };
	const char *const				skeleton = "models/players/_humanoid/_humanoid.gla";
	const idStr						output			= "def/cinematic2_actors.def";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 cinematic2 actor bundle already exists" );
		return;
	}
	idList<idStr> owned;
	idStr		  definitions;
	bool		  success = true;
	for ( int actor = 0; actor < 3 && success; ++actor ) {
		const idStr stem		  = idStr( "cinematic2_" ) + names[ actor ];
		const idStr source		  = idStr( "models/players/" ) + names[ actor ];
		const idStr mesh		  = source + "/model.glm";
		const idStr skin		  = source + "/model_default.skin";
		const char *hiddenSurface = actor == 2 ? "l_arm_key" : NULL;
		const int	beforeMesh	  = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, stem, NULL, NULL, skin, 0.0f, true, &owned, NULL, hiddenSurface );
		success = owned.Num( ) > beforeMesh;
		char declaration[ 512 ];
		idStr::snPrintf( declaration, sizeof( declaration ),
						 "model %s_model\n{\nmesh models/jk2/%s.md5mesh\n"
						 "anim idle models/jk2/%s_both_stand5.md5anim\n",
						 stem.c_str( ), stem.c_str( ), stem.c_str( ) );
		definitions += declaration;
		AppendJK2ActorChannels( definitions );
		for ( int i = 0; clips[ actor ][ i ] != NULL && success; ++i ) {
			const idStr clip	 = idStr( "BOTH_" ) + clips[ actor ][ i ];
			idStr		clipStem = stem + "_" + clip;
			clipStem.ToLower( );
			const int beforeClip = owned.Num( );
			ExportSkeletal( base, mesh, skeleton, clipStem, NULL, clip, NULL, 0.0f, false, &owned );
			success = owned.Num( ) > beforeClip;
			idStr::snPrintf( declaration, sizeof( declaration ), "anim %s models/jk2/%s.md5anim\n", clip.c_str( ),
							 clipStem.c_str( ) );
			definitions += declaration;
		}
		if ( success && walkSpeeds[ actor ] > 0.0f ) {
			// Keep the scripted BOTH_WALK1 pose clip in place. Native AAS uses
			// a separate locomotion alias with the rate authored for this actor.
			const idStr walkStem   = stem + "_walk";
			const int	beforeWalk = owned.Num( );
			ExportSkeletal( base, mesh, skeleton, walkStem, NULL, "BOTH_WALK1", NULL, walkSpeeds[ actor ], false,
							&owned );
			success = owned.Num( ) > beforeWalk;
			definitions += va( "anim walk models/jk2/%s.md5anim\n", walkStem.c_str( ) );
		}
		idStr::snPrintf( declaration, sizeof( declaration ),
						 "}\nentityDef %s\n{\n\"inherit\" \"jan\"\n\"model\" \"%s_model\"\n"
						 "\"cinematic\" \"1\"\n\"passive\" \"1\"\n\"big_monster\" \"1\"\n"
						 "\"actor_fill_material\" \"1\"\n}\n",
						 stem.c_str( ), stem.c_str( ) );
		definitions += declaration;
	}
	if ( success && PublishGeneratedFile( output, definitions.c_str( ), definitions.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 cinematic2 Kyle, Galak and Imperial actors\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 cinematic2 actor export failed; incomplete owned outputs removed" );
}

static void ExportJK2Cinematic3Actors( const char *base ) {
	static const char *const kyle[]	  = { "SIT1",
										  "COCKPIT_HEADSHAKE",
										  "COCKPIT_HEADTILTRSTART",
										  "COCKPIT_HEADTILTRSTOP",
										  "COCKPIT_SIT",
										  "COCKPIT_TALKR1START",
										  "EXAMINE2",
										  "EXAMINE2START",
										  "EXAMINE2STOP",
										  "STAND1",
										  NULL };
	static const char *const jan[]	  = { "COCKPIT_SIT",
										  "COCKPIT_HEADSHAKE",
										  "COCKPIT_HEADTILTLSTART",
										  "COCKPIT_HEADTILTLSTOP",
										  "LEANLEFT2START",
										  "STAND1",
										  NULL };
	static const char *const mothma[] = {
		"STAND5",		  "EXAMINE1START", "EXAMINE1STOP", "HEADNOD",	 "HEADSHAKE",
		"HEADTILTLSTART", "HEADTILTLSTOP", "REACH1START",  "REACH1STOP", "TALKGESTURE1",
		"TALKGESTURE10",  "TALKGESTURE9",  "STAND1",	   NULL };
	static const char *const names[] = { "kyle", "jan", "monmothma" };
	static const char *const		stems[]	 = { "cinematic3_kyle", "cinematic3_jan", "cinematic3_mon_mothma" };
	static const char *const *const clips[]	 = { kyle, jan, mothma };
	const char *const				skeleton = "models/players/_humanoid/_humanoid.gla";
	const idStr						output	 = "def/cinematic3_actors.def";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 cinematic3 actor bundle already exists" );
		return;
	}
	idList<idStr> owned;
	idStr		  definitions;
	bool		  success = true;
	for ( int actor = 0; actor < 3 && success; ++actor ) {
		const char *stem	   = stems[ actor ];
		const idStr source	   = idStr( "models/players/" ) + names[ actor ];
		const idStr mesh	   = source + "/model.glm";
		const idStr skin	   = source + "/model_default.skin";
		const int	beforeMesh = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, stem, NULL, NULL, skin, 0.0f, true, &owned );
		success		   = owned.Num( ) > beforeMesh;
		idStr idle	   = idStr( "BOTH_" ) + clips[ actor ][ 0 ];
		idStr idleStem = idStr( stem ) + "_" + idle;
		idleStem.ToLower( );
		char declaration[ 512 ];
		idStr::snPrintf( declaration, sizeof( declaration ),
						 "model %s_model\n{\nmesh models/jk2/%s.md5mesh\n"
						 "anim idle models/jk2/%s.md5anim\n",
						 stem, stem, idleStem.c_str( ) );
		definitions += declaration;
		AppendJK2ActorChannels( definitions );
		for ( int i = 0; clips[ actor ][ i ] != NULL && success; ++i ) {
			const idStr clip	 = idStr( "BOTH_" ) + clips[ actor ][ i ];
			idStr		clipStem = idStr( stem ) + "_" + clip;
			clipStem.ToLower( );
			const int beforeClip = owned.Num( );
			ExportSkeletal( base, mesh, skeleton, clipStem, NULL, clip, NULL, 0.0f, false, &owned );
			success = owned.Num( ) > beforeClip;
			idStr::snPrintf( declaration, sizeof( declaration ), "anim %s models/jk2/%s.md5anim\n", clip.c_str( ),
							 clipStem.c_str( ) );
			definitions += declaration;
		}
		idStr::snPrintf( declaration, sizeof( declaration ),
						 "}\nentityDef %s\n{\n\"inherit\" \"jan\"\n\"model\" \"%s_model\"\n"
						 "\"cinematic\" \"1\"\n\"static\" \"1\"\n\"passive\" \"1\"\n\"big_monster\" \"1\"\n"
						 "\"actor_fill_material\" \"1\"\n}\n",
						 stem, stem );
		definitions += declaration;
	}
	if ( success && PublishGeneratedFile( output, definitions.c_str( ), definitions.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 cinematic3 Kyle, Jan and Mon Mothma actors\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 cinematic3 actor export failed; incomplete owned outputs removed" );
}

// Raven JK2 cgame/cg_players.cpp loads LOWERSOUNDS relative to the
// actor's source model. The SDK frame commands are numbered from one.
static bool ReadJK2FootstepFrames( const char *base, const char *actor, const char *cue, const char *const *sourceClips,
								   int clipCount, idList<int> *frames ) {
	const idStr			  metadataPath = va( "models/players/%s/animsounds.cfg", actor );
	const idStr			  samplePrefix = va( "sound/player/footsteps/%s", cue );
	assetSet_t			  assets;
	assetReference_t	  reference;
	idList<unsigned char> metadata;
	idList<unsigned char> configuration;
	if ( !OpenSources( base, assets ) || !assets.Find( metadataPath, reference ) ||
		 !assets.Read( reference, metadata, 1024u * 1024u ) || metadata.Num( ) == 0 ||
		 memchr( metadata.Ptr( ), 0, metadata.Num( ) ) != NULL ||
		 !assets.Find( "models/players/_humanoid/animation.cfg", reference ) ||
		 !assets.Read( reference, configuration, 1024u * 1024u ) ) {
		common->Warning( "jkxQ3Convert: cannot read retail movement cues for '%s'", actor );
		return false;
	}
	idList<ravenClip_t> clips;
	clips.SetNum( clipCount );
	for ( int i = 0; i < clipCount; ++i ) {
		if ( !ReadRavenClip( configuration.Ptr( ), configuration.Num( ), sourceClips[ i ], idMath::INT_MAX,
							 clips[ i ] ) ) {
			common->Warning( "jkxQ3Convert: invalid source movement clip '%s' for '%s'", sourceClips[ i ], actor );
			return false;
		}
	}
	metadata.Append( 0 );
	idLexer lexer;
	lexer.SetFlags( LEXFL_ALLOWPATHNAMES | LEXFL_NOERRORS | LEXFL_NOWARNINGS | LEXFL_NOSTRINGCONCAT );
	if ( !lexer.LoadMemory( reinterpret_cast<const char *>( metadata.Ptr( ) ), metadata.Num( ) - 1, metadataPath ) ) {
		return false;
	}
	idToken token;
	bool	foundLower = false;
	while ( lexer.ReadToken( &token ) ) {
		if ( token.Icmp( "LOWERSOUNDS" ) == 0 ) {
			foundLower = lexer.ExpectTokenString( "{" );
			break;
		}
		if ( token.Icmp( "UPPERSOUNDS" ) != 0 || !lexer.ExpectTokenString( "{" ) ||
			 !lexer.SkipBracedSection( false ) ) {
			return false;
		}
	}
	if ( !foundLower ) {
		common->Warning( "jkxQ3Convert: missing LOWERSOUNDS in '%s'", metadataPath.c_str( ) );
		return false;
	}
	bool closed = false;
	while ( lexer.ReadToken( &token ) ) {
		if ( token == "}" ) {
			closed = true;
			break;
		}
		int index = 0;
		while ( index < clipCount && token.Icmp( sourceClips[ index ] ) != 0 ) {
			++index;
		}
		if ( index == clipCount ) {
			lexer.SkipRestOfLine( );
			continue;
		}
		idToken offset;
		idToken sample;
		if ( !lexer.ReadTokenOnLine( &offset ) || !lexer.ReadTokenOnLine( &sample ) ) {
			common->Warning( "jkxQ3Convert: malformed retail movement cue in '%s'", metadataPath.c_str( ) );
			return false;
		}
		if ( idStr::Icmpn( sample, "sound/player/footsteps/", 23 ) != 0 ) {
			lexer.SkipRestOfLine( );
			continue;
		}
		// Allow path punctuation, then consume the Raven printf marker as
		// three lexer tokens: sound/player/footsteps/boot, %, d.wav.
		idToken percent;
		idToken suffix;
		idToken first;
		idToken last;
		idToken probability;
		if ( sample.Icmp( samplePrefix ) != 0 || !lexer.ReadTokenOnLine( &percent ) || percent != "%" ||
			 !lexer.ReadTokenOnLine( &suffix ) || suffix.Icmp( "d.wav" ) != 0 || !lexer.ReadTokenOnLine( &first ) ||
			 !lexer.ReadTokenOnLine( &last ) || !lexer.ReadTokenOnLine( &probability ) ) {
			common->Warning( "jkxQ3Convert: malformed retail footstep path or sample range in '%s'",
							 metadataPath.c_str( ) );
			return false;
		}
		lexer.SkipRestOfLine( );
		char	  *end	 = NULL;
		const long frame = strtol( offset.c_str( ), &end, 10 );
		// Retail zero probability means unconditional. The converted
		// movement clips use the same four-variant family for each actor.
		if ( end == offset.c_str( ) || *end != '\0' || frame < 0 || frame >= clips[ index ].count || first != "1" ||
			 last != "4" || ( probability != "0" && probability != "100" ) || frames[ index ].Num( ) >= 32 ) {
			common->Warning( "jkxQ3Convert: unsupported retail footstep for '%s' clip '%s'", actor,
							 sourceClips[ index ] );
			return false;
		}
		const int nativeFrame = clips[ index ].frameRate < 0 ? clips[ index ].count - int( frame ) : int( frame ) + 1;
		if ( frames[ index ].FindIndex( nativeFrame ) >= 0 ) {
			common->Warning( "jkxQ3Convert: duplicate retail footstep for '%s' clip '%s'", actor,
							 sourceClips[ index ] );
			return false;
		}
		frames[ index ].Append( nativeFrame );
	}
	if ( !closed || lexer.HadError( ) ) {
		common->Warning( "jkxQ3Convert: unclosed or invalid LOWERSOUNDS in '%s'", metadataPath.c_str( ) );
		return false;
	}
	for ( int i = 0; i < clipCount; ++i ) {
		if ( frames[ i ].Num( ) == 0 ) {
			common->Warning( "jkxQ3Convert: missing retail footsteps for '%s' clip '%s'", actor, sourceClips[ i ] );
			return false;
		}
	}
	return true;
}

static void AppendJK2FootstepAnimation( idStr &definition, const char *alias, const char *path,
										const idList<int> &frames, bool syncCycle = false ) {
	definition += va( "anim %s %s\n{\n", alias, path );
	if ( syncCycle ) {
		definition += "sync_cycle\n";
	}
	for ( int eventIndex = 0; eventIndex < frames.Num( ); ++eventIndex ) {
		definition += va( "frame %d footstep\n", frames[ eventIndex ] );
	}
	definition += "}\n";
}

static bool AppendJK2WalkRunFootsteps( const char *base, const char *actor, const char *cue, const char *walk,
									   const char *run, idStr &definition, bool syncCycle = false ) {
	const char *const sourceClips[] = { "BOTH_WALK1", "BOTH_RUN1" };
	idList<int>		  frames[ 2 ];
	if ( !ReadJK2FootstepFrames( base, actor, cue, sourceClips, 2, frames ) ) {
		return false;
	}
	AppendJK2FootstepAnimation( definition, "walk", va( "models/jk2/%s.md5anim", walk ), frames[ 0 ], syncCycle );
	AppendJK2FootstepAnimation( definition, "run", va( "models/jk2/%s.md5anim", run ), frames[ 1 ], syncCycle );
	return true;
}

static void ExportJK2NpcFootsteps( const char *base ) {
	const idStr output = "sound/footsteps.sndshd";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 footstep shader already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	const char *const cues[] = { "boot", "clank" };
	idStr			  declaration;
	idList<idStr>	  owned;
	uint64_t		  outputBudget = 8u * 1024u * 1024u;
	uint64_t		  workBudget   = bspSettings_t( ).maximumReferences;
	bool			  success	   = true;
	for ( const char *cue : cues ) {
		declaration += va( "footstep_%s\n{\nminDistance 40\nmaxDistance 600\n", cue );
		for ( int sample = 1; sample <= 4; ++sample ) {
			assetReference_t reference;
			const idStr		 source = va( "sound/player/footsteps/%s%d.wav", cue, sample );
			const idStr		 path	= va( "sound/jk2/footstep_%s%d.wav", cue, sample );
			if ( !assets.Find( source, reference ) ||
				 !ExportResolvedSound( assets, reference, path, 1024u * 1024u, &outputBudget, &workBudget ) ) {
				success = false;
				break;
			}
			owned.Append( path );
			declaration += path + "\n";
		}
		declaration += "}\n";
		if ( !success ) {
			break;
		}
	}
	if ( success && PublishGeneratedFile( output, declaration.c_str( ), declaration.Length( ) ) ) {
		if ( DeclManager_RegisterFile( output, DECL_SOUND ) ) {
			common->Printf( "jkxQ3Convert: exported JK2 NPC boot and clank footstep samples\n" );
			return;
		}
		fileSystem->RemoveFileChecked( output );
	}
	for ( int index = owned.Num( ) - 1; index >= 0; --index ) {
		fileSystem->RemoveFileChecked( owned[ index ] );
	}
	common->Warning( "jkxQ3Convert: JK2 NPC footstep export failed; incomplete owned outputs removed" );
}

static const char *const jk2JanMesh			 = "models/players/jan/model.glm";
static const char *const jk2HumanoidSkeleton = "models/players/_humanoid/_humanoid.gla";

static void ExportJK2JanGameplay( const char *base ) {
	const char *const skin		 = "models/players/jan/model_default.skin";
	const char *const descriptor = "def/jan_gameplay_media.def";
	if ( fileSystem->ReadFile( descriptor, NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 gameplay Jan media already exists" );
		return;
	}
	idList<idStr> owned;
	ExportSkeletal( base, jk2JanMesh, jk2HumanoidSkeleton, "jan", NULL, NULL, skin, 0.0f, false, &owned, NULL, NULL,
					NULL, 1, false, NULL, true );
	const char *const clips[]	= { "BOTH_STAND1", "BOTH_WALK1",  "BOTH_RUN1",			 "BOTH_DEATH1",
									"BOTH_DEATH2", "BOTH_DEATH3", "BOTH_DEATH_CROUCHED", "BOTH_FALLDEATH1INAIR" };
	const char *const aliases[] = {
		"idle", "walk", "run", "death1", "death2", "death3", "death_crouched", "BOTH_FALLDEATH1INAIR" };
	const float		  speeds[]	 = { 0.0f, 55.0f, 200.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
	idStr			  definition = "model jan_gameplay_media\n{\nmesh models/jk2/jan.md5mesh\n"
								   "offset ( 0 0 24 )\n";
	AppendJK2ActorChannels( definition, true );
	const int count	  = int( sizeof( clips ) / sizeof( clips[ 0 ] ) );
	bool	  success = owned.Num( ) > 0;
	for ( int i = 0; i < count && success; ++i ) {
		const idStr stem   = idStr( "jan_" ) + aliases[ i ];
		const int	before = owned.Num( );
		ExportSkeletal( base, jk2JanMesh, jk2HumanoidSkeleton, stem, NULL, clips[ i ], NULL, speeds[ i ], false, &owned,
						NULL, NULL, NULL, 1, false, NULL, true );
		success = owned.Num( ) == before + 1;
		definition += va( "anim %s models/jk2/%s.md5anim\n", aliases[ i ], stem.c_str( ) );
	}
	definition += "}\n";
	if ( success && PublishGeneratedFile( descriptor, definition.c_str( ), definition.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 gameplay Jan and authored death clips\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 gameplay Jan export failed; incomplete owned outputs removed" );
}

static void ExportJK2JanCrouch( const char *base ) {
	const idStr output = "def/jan_crouch.def";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 Jan crouch declaration already exists" );
		return;
	}
	const char *const clips[]	   = { "BOTH_CROUCH1IDLE", "BOTH_CROUCH1WALK", "BOTH_CROUCH1WALKBACK" };
	const char *const aliases[]	   = { "crouch_idle", "crouch_walk", "crouch_walk_backwards" };
	const float		  rootSpeeds[] = { 0.0f, 35.0f, 0.0f };
	idList<idStr>	  owned;
	idStr			  definition = "model jan_crouch_model\n{\ninherit jan_model\n";
	for ( int i = 0; i < 3; ++i ) {
		const idStr stem   = idStr( "jan_" ) + aliases[ i ];
		const int	before = owned.Num( );
		ExportSkeletal( base, jk2JanMesh, jk2HumanoidSkeleton, stem, NULL, clips[ i ], NULL, rootSpeeds[ i ], false,
						&owned, NULL, NULL, NULL, 1, false, NULL, true );
		if ( owned.Num( ) == before ) {
			break;
		}
		definition += va( "anim %s models/jk2/%s.md5anim\n", aliases[ i ], stem.c_str( ) );
	}
	const bool footsteps = AppendJK2WalkRunFootsteps( base, "jan", "boot", "jan_walk", "jan_run", definition, true );
	definition += "}\n";
	if ( footsteps && owned.Num( ) == 3 && PublishGeneratedFile( output, definition.c_str( ), definition.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported three JK2 Jan crouch clips\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 Jan crouch export failed; incomplete owned outputs removed" );
}

static void ExportJK2JanLift( const char *base ) {
	const idStr output = "def/jan_lift.def";
	if ( fileSystem->ReadFile( "def/jan_crouch.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export the JK2 Jan crouch bundle before the lift clip" );
		return;
	}
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 Jan lift declaration already exists" );
		return;
	}
	idList<idStr> owned;
	ExportSkeletal( base, jk2JanMesh, jk2HumanoidSkeleton, "jan_both_headnod", NULL, "BOTH_HEADNOD", NULL, 0.0f, false,
					&owned, NULL, NULL, NULL, 1, false, NULL, true );
	// The split-channel model needs the same center-to-feet offset as base Jan.
	idStr	   definition = "model jan_lift_model\n{\ninherit jan_gameplay_media\n"
							"anim crouch_idle models/jk2/jan_crouch_idle.md5anim\n"
							"anim crouch_walk models/jk2/jan_crouch_walk.md5anim\n"
							"anim crouch_walk_backwards models/jk2/jan_crouch_walk_backwards.md5anim\n"
							"anim BOTH_HEADNOD models/jk2/jan_both_headnod.md5anim\n";
	const bool footsteps = AppendJK2WalkRunFootsteps( base, "jan", "boot", "jan_walk", "jan_run", definition, true );
	definition += "}\n";
	if ( footsteps && owned.Num( ) == 1 && PublishGeneratedFile( output, definition.c_str( ), definition.Length( ) ) ) {
		if ( DeclManager_RegisterFile( output, DECL_ENTITYDEF ) ) {
			common->Printf( "jkxQ3Convert: exported the JK2 Jan lift head nod\n" );
			return;
		}
		fileSystem->RemoveFileChecked( output );
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 Jan lift export failed; incomplete owned outputs removed" );
}

static void ExportJK2JanArmed( const char *base ) {
	const idStr output = "def/jan_armed.def";
	if ( fileSystem->ReadFile( "def/jan_lift.def", NULL ) <= 0 ||
		 fileSystem->ReadFile( "def/shuttle_guards.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export the Jan lift and shuttle guard bundles before arming Jan" );
		return;
	}
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 armed Jan declaration already exists" );
		return;
	}
	skeletalAttachment_t hand = { "*r_hand", idStr( ), vec3_origin, ang_zero };
	ExportSkeletal( base, jk2JanMesh, jk2HumanoidSkeleton, NULL, NULL, NULL, NULL, 0.0f, false, NULL, &hand );
	if ( hand.joint.Icmp( "rhang_tag_bone" ) != 0 ) {
		common->Warning( "jkxQ3Convert: Jan's retail right-hand weapon tag is missing" );
		return;
	}
	idList<idStr> owned;
	ExportSkeletal( base, jk2JanMesh, jk2HumanoidSkeleton, "jan_ranged_attack", NULL, "BOTH_ATTACK3", NULL, 0.0f, false,
					&owned, NULL, NULL, NULL, 1, false, NULL, true );
	idStr definition = "model jan_armed_model\n{\ninherit jan_lift_model\n"
					   "anim ranged_attack models/jk2/jan_ranged_attack.md5anim\n"
					   "{\nframe 2 ai_attack weapon rhand\n}\n}\n"
					   "entityDef jan_e11_held\n{\n\"inherit\" \"e11_held\"\n";
	definition += va( "\"joint\" \"%s\"\n\"joint_local_offset\" \"%.9g %.9g %.9g\"\n\"angles\" \"%.9g %.9g %.9g\"\n}\n",
					  hand.joint.c_str( ), double( hand.offset.x ), double( hand.offset.y ), double( hand.offset.z ),
					  double( hand.angles.pitch ), double( hand.angles.yaw ), double( hand.angles.roll ) );
	if ( owned.Num( ) == 1 && PublishGeneratedFile( output, definition.c_str( ), definition.Length( ) ) ) {
		if ( DeclManager_RegisterFile( output, DECL_ENTITYDEF ) ) {
			common->Printf( "jkxQ3Convert: exported the JK2 armed Jan model declaration\n" );
			return;
		}
		fileSystem->RemoveFileChecked( output );
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 armed Jan export failed; incomplete owned outputs removed" );
}

static void ExportJK2JanBooth( const char *base ) {
	const idStr output = "def/jan_booth.def";
	if ( fileSystem->ReadFile( "def/jan_armed.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export the armed Jan bundle before the booth animations" );
		return;
	}
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 Jan booth declaration already exists" );
		return;
	}
	idList<idStr> owned;
	idStr		  definition = "model jan_booth_model\n{\ninherit jan_armed_model\n";
	for ( const janBoothClip_t &clip : janBoothClips ) {
		const int before = owned.Num( );
		ExportSkeletal( base, jk2JanMesh, jk2HumanoidSkeleton, clip.stem, NULL, clip.clip, NULL, 0.0f, false, &owned,
						NULL, NULL, NULL, 1, false, NULL, true );
		if ( owned.Num( ) == before ) {
			break;
		}
		definition += va( "anim %s models/jk2/%s.md5anim\n", clip.clip, clip.stem );
	}
	definition += "}\n";
	if ( owned.Num( ) == int( sizeof( janBoothClips ) / sizeof( janBoothClips[ 0 ] ) ) &&
		 PublishGeneratedFile( output, definition.c_str( ), definition.Length( ) ) ) {
		if ( DeclManager_RegisterFile( output, DECL_ENTITYDEF ) ) {
			common->Printf( "jkxQ3Convert: exported three JK2 Jan booth animations\n" );
			return;
		}
		fileSystem->RemoveFileChecked( output );
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 Jan booth export failed; incomplete owned outputs removed" );
}

static bool ExportJK2ShuttleGuardVoices( const char *base, idList<idStr> &owned ) {
	static const char *const clips[]	= { "pain25", "pain50", "pain75", "pain100", "death1", "death2", "death3" };
	const idStr				 descriptor = "sound/shuttle_guard.sndshd";
	if ( fileSystem->ReadFile( descriptor, NULL ) >= 0 || fileSystem->ReadFile( descriptor + ".pending", NULL ) >= 0 ) {
		return false;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return false;
	}
	uint64_t outputBudget = 8u * 1024u * 1024u;
	uint64_t workBudget	  = bspSettings_t( ).maximumReferences;
	idStr	 declarations;
	for ( int i = 0; i < int( sizeof( clips ) / sizeof( clips[ 0 ] ) ); ++i ) {
		const idStr		 source = idStr( "sound/chars/st1/misc/" ) + clips[ i ] + ".mp3";
		const idStr		 sample = idStr( "sound/jk2/shuttle_guard_" ) + clips[ i ] + ".wav";
		assetReference_t reference;
		if ( !ResolveIcarusSound( assets, source.c_str( ), reference ) ||
			 !ExportResolvedSound( assets, reference, sample, 1024u * 1024u, &outputBudget, &workBudget ) ) {
			common->Warning( "jkxQ3Convert: cannot export shuttle guard voice '%s'", source.c_str( ) );
			return false;
		}
		owned.Append( sample );
		// Match the distance endpoints of Raven's normal voice channel.
		if ( i < 4 ) {
			declarations +=
				va( "shuttle_guard_%s\n{\nminDistance 768\nmaxDistance 2018\n%s\n}\n", clips[ i ], sample.c_str( ) );
		} else {
			if ( i == 4 ) {
				declarations += "shuttle_guard_death\n{\nminDistance 768\nmaxDistance 2018\n";
			}
			declarations += sample + "\n";
		}
	}
	declarations += "}\n";
	if ( uint64_t( declarations.Length( ) ) > outputBudget ||
		 !PublishGeneratedFile( descriptor, declarations.c_str( ), declarations.Length( ) ) ) {
		return false;
	}
	owned.Append( descriptor );
	return true;
}

static void ExportJK2LabMiners( const char *base ) {
	const idStr descriptor = "def/base_lab_miners.def";
	if ( fileSystem->ReadFile( "def/shuttle_guards.def", NULL ) <= 0 || fileSystem->ReadFile( descriptor, NULL ) >= 0 ||
		 fileSystem->ReadFile( descriptor + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: lab miners require the existing shuttle guard bundle and unowned outputs" );
		return;
	}
	idList<idStr> owned;
	ExportSkeletal( base, "models/players/stormtrooper/model.glm", "models/players/_humanoid/_humanoid.gla",
					"base_miner_grip", NULL, "BOTH_FORCEGRIP1", NULL, 0.0f, false, &owned );
	const char definition[] = "model base_lab_miner_model\n{\ninherit stormtrooper_model\n"
							  "anim BOTH_FORCEGRIP1 models/jk2/base_miner_grip.md5anim\n}\n"
							  "entityDef base_lab_miner\n{\n\"inherit\" \"stormtrooper\"\n"
							  "\"model\" \"base_lab_miner_model\"\n\"cinematic\" \"1\"\n\"passive\" \"1\"\n}\n";
	if ( owned.Num( ) == 1 && PublishGeneratedFile( descriptor, definition, sizeof( definition ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 lab miner guard overlay and authored grip clip\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: lab miner overlay export failed" );
}

static void ExportJK2E11Effects( const char *base );
static void ExportJK2HumanoidAF( const char *base );

static bool ExportJK2StormtrooperClips( const char *base, const char *mesh, const char *skeleton, const char *stem,
										bool anatomicalHumanoid, idList<idStr> &owned, idStr &definitions ) {
	const char *const clips[]	   = { "BOTH_STAND3",	   "BOTH_WALK1",		   "BOTH_RUN1",
									   "BOTH_PAIN1",	   "BOTH_ATTACK3",		   "BOTH_CROUCH1IDLE",
									   "BOTH_CROUCH1WALK", "BOTH_CROUCH1WALKBACK", "BOTH_FALLDEATH1INAIR" };
	const float		  rootSpeeds[] = { 0.0f, 55.0f, 200.0f, 0.0f, 0.0f, 0.0f, 35.0f, 35.0f, 0.0f };
	const char *const aliases[]	   = { "idle",
									   "walk",
									   "run",
									   "pain",
									   "ranged_attack",
									   "crouch_idle",
									   "crouch_walk",
									   "crouch_walk_backwards",
									   "BOTH_FALLDEATH1INAIR" };
	const int		  clipCount	   = int( sizeof( clips ) / sizeof( clips[ 0 ] ) );
	for ( int i = 0; i < clipCount; ++i ) {
		const idStr clipStem   = idStr( stem ) + "_" + aliases[ i ];
		const int	beforeClip = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, clipStem, NULL, clips[ i ], NULL, rootSpeeds[ i ], false, &owned, NULL,
						NULL, NULL, 1, false, NULL, anatomicalHumanoid );
		if ( owned.Num( ) == beforeClip ) {
			return false;
		}
		if ( i != 1 && i != 2 ) {
			definitions += va( "anim %s models/jk2/%s.md5anim\n", aliases[ i ], clipStem.c_str( ) );
		}
		if ( idStr::Icmp( aliases[ i ], "ranged_attack" ) == 0 ) {
			definitions += "{\nframe 2 ai_attack weapon rhand\n}\n";
		}
	}
	// Raven's standing deaths and its dedicated crouched death share the same skeleton.
	const int deathCount = anatomicalHumanoid ? 26 : 3;
	for ( int death = 1; death <= deathCount; ++death ) {
		const idStr clipName = death <= 25 ? va( "BOTH_DEATH%d", death ) : "BOTH_DEATH_CROUCHED";
		const idStr alias	 = death <= 25 ? va( "death%d", death ) : "death_crouched";
		const idStr clipStem = idStr( stem ) + "_" + alias;
		const int	before	 = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, clipStem, NULL, clipName, NULL, 0.0f, false, &owned, NULL, NULL, NULL, 1,
						false, NULL, anatomicalHumanoid );
		if ( owned.Num( ) != before + 1 ) {
			return false;
		}
		definitions += va( "anim %s models/jk2/%s.md5anim\n", alias.c_str( ), clipStem.c_str( ) );
	}
	const idStr walk = idStr( stem ) + "_walk";
	const idStr run	 = idStr( stem ) + "_run";
	return AppendJK2WalkRunFootsteps( base, "stormtrooper", "clank", walk.c_str( ), run.c_str( ), definitions );
}

static void ExportJK2AnatomicalStormtrooper( const char *base ) {
	const char *const stem	 = "stormtrooper_af";
	const idStr		  output = "def/stormtrooper_af_model.def";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: experimental anatomical stormtrooper already exists" );
		return;
	}
	idList<idStr> owned;
	const char	 *mesh	   = "models/players/stormtrooper/model.glm";
	const char	 *skeleton = "models/players/_humanoid/_humanoid.gla";
	const char	 *skin	   = "models/players/stormtrooper/model_default.skin";
	idStr		  definitions = "// JKX anatomical guard profile 2\nmodel stormtrooper_af_model\n{\nmesh "
								"models/jk2/stormtrooper_af.md5mesh\noffset ( 0 0 24 )\n"
								"channel torso ( *lower_lumbar *Motion )\nchannel legs ( *origin -*lower_lumbar -*Motion )\n";
	ExportSkeletal( base, mesh, skeleton, stem, NULL, NULL, skin, 0.0f, true, &owned, NULL, NULL, NULL, 1, false, NULL,
					true );
	if ( owned.Num( ) > 0 && ExportJK2StormtrooperClips( base, mesh, skeleton, stem, true, owned, definitions ) ) {
		definitions += "}\n";
		if ( PublishGeneratedFile( output, definitions.c_str( ), definitions.Length( ) ) ) {
			common->Printf( "jkxQ3Convert: exported unbound anatomical stormtrooper model and all guard clips\n" );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: anatomical stormtrooper failed; incomplete owned outputs removed" );
}

static bool JK2AnatomicalGuardReady( ) {
	const char *path = "def/stormtrooper_af_model.def";
	idFileLocal file( fileSystem->OpenFileRead( path ) );
	if ( static_cast<idFile *>( file ) == NULL || file->Length( ) <= 0 || file->Length( ) > 16384 ) {
		return false;
	}
	idList<char> bytes;
	bytes.SetNum( file->Length( ) + 1 );
	if ( file->Read( bytes.Ptr( ), bytes.Num( ) - 1 ) != bytes.Num( ) - 1 ) {
		return false;
	}
	bytes[ bytes.Num( ) - 1 ] = '\0';
	const idStr definition( bytes.Ptr( ) );
	if ( definition.Find( "// JKX anatomical guard profile 2" ) < 0 ) {
		return false;
	}
	idLexer lexer( bytes.Ptr( ), bytes.Num( ) - 1, path,
				   LEXFL_ALLOWPATHNAMES | LEXFL_NOSTRINGCONCAT | LEXFL_NOFATALERRORS );
	idToken token;
	if ( !lexer.ExpectTokenString( "model" ) || !lexer.ReadToken( &token ) || token != "stormtrooper_af_model" ||
		 !lexer.ExpectTokenString( "{" ) ) {
		return false;
	}
	bool hasOffset	  = false;
	bool hasMesh	  = false;
	bool deaths[ 26 ] = { };
	int	 depth		  = 1;
	while ( depth > 0 && lexer.ReadToken( &token ) ) {
		if ( token == "{" ) {
			++depth;
		} else if ( token == "}" ) {
			--depth;
		} else if ( depth == 1 && token == "offset" ) {
			idVec3 offset;
			if ( hasOffset || !lexer.Parse1DMatrix( 3, offset.ToFloatPtr( ) ) ||
				 !offset.Compare( idVec3( 0.0f, 0.0f, 24.0f ), 0.0001f ) ) {
				return false;
			}
			hasOffset = true;
		} else if ( depth == 1 && token == "mesh" ) {
			if ( hasMesh || !lexer.ReadToken( &token ) || token != "models/jk2/stormtrooper_af.md5mesh" ) {
				return false;
			}
			hasMesh = true;
		} else if ( depth == 1 && token == "anim" ) {
			idToken alias;
			idToken animationPath;
			if ( !lexer.ReadToken( &alias ) || !lexer.ReadToken( &animationPath ) ) {
				return false;
			}
			for ( int number = 1; number <= 26; ++number ) {
				const idStr expected = number <= 25 ? va( "death%d", number ) : "death_crouched";
				if ( alias != expected ) {
					continue;
				}
				const idStr output = idStr( "models/jk2/stormtrooper_af_" ) + expected + ".md5anim";
				if ( deaths[ number - 1 ] || animationPath != output ) {
					return false;
				}
				deaths[ number - 1 ] = true;
				break;
			}
		}
	}
	if ( depth != 0 || !hasOffset || !hasMesh || lexer.HadError( ) || lexer.ReadToken( &token ) ) {
		return false;
	}
	for ( int number = 1; number <= 26; ++number ) {
		const idStr alias  = number <= 25 ? va( "death%d", number ) : "death_crouched";
		const idStr output = idStr( "models/jk2/stormtrooper_af_" ) + alias + ".md5anim";
		if ( !deaths[ number - 1 ] || fileSystem->ReadFile( output, NULL ) <= 0 ) {
			return false;
		}
	}
	return fileSystem->ReadFile( "models/jk2/stormtrooper_af.md5mesh", NULL ) > 0;
}

static void ExportJK2ShuttleGuards( const char *base ) {
	const char *mesh	 = "models/players/stormtrooper/model.glm";
	const char *skin	 = "models/players/stormtrooper/model_default.skin";
	const char *skeleton = "models/players/_humanoid/_humanoid.gla";
	const char *stem	 = "stormtrooper";
	const idStr output	 = "def/shuttle_guards.def";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 shuttle guard bundle already exists" );
		return;
	}

	if ( fileSystem->ReadFile( "def/e11_effects.def", NULL ) <= 0 ) {
		ExportJK2E11Effects( base );
		if ( fileSystem->ReadFile( "def/e11_effects.def", NULL ) <= 0 ) {
			return;
		}
	}
	if ( fileSystem->ReadFile( "af/jk2_humanoid.af", NULL ) <= 0 ) {
		ExportJK2HumanoidAF( base );
		if ( fileSystem->ReadFile( "af/jk2_humanoid.af", NULL ) <= 0 ) {
			return;
		}
	}
	if ( fileSystem->ReadFile( "def/stormtrooper_af_model.def", NULL ) <= 0 ) {
		ExportJK2AnatomicalStormtrooper( base );
	}
	if ( !JK2AnatomicalGuardReady( ) ) {
		common->Warning(
			"jkxQ3Convert: anatomical guard bundle is stale or incomplete; refresh its owned outputs first" );
		return;
	}
	idList<idStr> owned;
	idVec3				 muzzle = vec3_origin;
	skeletalAttachment_t rifle = { "*r_hand", idStr( ), vec3_origin, ang_zero };
	ExportSkeletal( base, mesh, skeleton, stem, NULL, NULL, skin, 0.0f, true, &owned, &rifle );
	bool success = owned.Num( ) > 0;
	if ( success ) {
		const int beforeRifle = owned.Num( );
		ExportSkeletal( base, "models/weapons2/blaster_r/blaster_w.glm", "*default", "e11_world", NULL, NULL, "-", 0.0f,
						false, &owned, NULL, NULL, NULL, 1, false, &muzzle );
		success = owned.Num( ) > beforeRifle;
	}
	idStr definitions = "model stormtrooper_model\n{\nmesh models/jk2/stormtrooper.md5mesh\n"
						"channel torso ( *lower_lumbar *Motion )\nchannel legs ( *origin -*lower_lumbar -*Motion )\n";
	success = success && ExportJK2StormtrooperClips( base, mesh, skeleton, stem, false, owned, definitions );
	// Raven's default hfov is 90 degrees on each side. The SDK takes the full angle.
	definitions +=
		"}\nentityDef stormtrooper\n{\n\"inherit\" \"humanoid_death\"\n"
		"\"spawnclass\" \"idAI\"\n\"voice_profile\" \"stormtrooper\"\n"
		"\"snd_footstep\" \"footstep_clank\"\n"
		"\"model\" \"stormtrooper_af_model\"\n\"health\" \"30\"\n\"team\" \"1\"\n"
		"\"fov\" \"180\"\n"
		"\"use_aas\" \"aas32\"\n\"mins\" \"-16 -16 0\"\n\"maxs\" \"16 16 64\"\n"
		"\"action_rangedAttack\" \"1\"\n\"action_rangedAttack_anim\" \"ranged_attack\"\n"
		"\"action_rangedAttack_rate\" \"0.8\"\n\"action_rangedAttack_overrideLegs\" \"0\"\n"
		"\"def_attack_e11\" \"projectile_e11_guard\"\n\"attack_e11_accuracy\" \"1\"\n"
		"\"painThreshold\" \"1\"\n\"def_attach_e11\" \"e11_held\"\n"
		"\"crouch_weapon_spine\" \"1\"\n"
		"\"e11_drop\" \"1\"\n"
		"\"death_af_model\" \"stormtrooper_af_model\"\n"
		"\"snd_pain_small\" \"shuttle_guard_pain25\"\n"
		"\"snd_pain_medium\" \"shuttle_guard_pain50\"\n"
		"\"snd_pain_large\" \"shuttle_guard_pain75\"\n"
		"\"snd_pain_huge\" \"shuttle_guard_pain100\"\n"
		"\"snd_death\" \"shuttle_guard_death\"\n}\n"
		"entityDef projectile_e11_guard\n{\n\"inherit\" \"e11_player_projectile\"\n"
		"\"snd_attack\" \"e11_player_fire\"\n\"snd_attack_alt\" \"e11_player_alt_fire\"\n"
		"\"death_only_player_impulse\" \"1\"\n"
		"\"def_damage\" \"damage_e11_guard\"\n\"velocity\" \"1150 0 0\"\n"
		"\"impact_gib\" \"0\"\n"
		"\"push\" \"300\"\n}\n"
		"entityDef damage_e11_guard\n{\n\"inherit\" \"damage_blaster\"\n"
		"\"damage\" \"12\"\n\"knockback\" \"0\"\n\"noDifficultyScale\" \"1\"\n\"noDynamicProtection\" \"1\"\n}\n";
	definitions += "model e11_world_model\n{\nmesh models/jk2/e11_world.md5mesh\n}\n"
				   "entityDef e11_held\n{\n\"spawnclass\" \"idAnimatedEntity\"\n"
				   "\"model\" \"e11_world_model\"\n"
				   "\"noclipmodel\" \"1\"\n\"remove\" \"1\"\n\"weapon_attachment\" \"1\"\n";
	definitions += va( "\"joint\" \"%s\"\n\"joint_local_offset\" \"%.9g %.9g %.9g\"\n"
					   "\"angles\" \"%.9g %.9g %.9g\"\n"
					   "\"muzzle_attack\" \"e11\"\n\"muzzle_offset\" \"%.9g %.9g %.9g\"\n}\n",
					   rifle.joint.c_str( ), double( rifle.offset.x ), double( rifle.offset.y ),
					   double( rifle.offset.z ), double( rifle.angles.pitch ), double( rifle.angles.yaw ),
					   double( rifle.angles.roll ), double( muzzle.x ), double( muzzle.y ), double( muzzle.z ) );
	if ( success && ExportJK2ShuttleGuardVoices( base, owned ) &&
		 PublishGeneratedFile( output, definitions.c_str( ), definitions.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 shuttle guard skeletal assets and voice cues\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 shuttle guard export failed; incomplete owned outputs removed" );
}

static void ExportJK2TurretEffects( const char *base );

static void ExportJK2BaseCeilingTurret( const char *base ) {
	if ( fileSystem->ReadFile( "def/turret_effects.def", NULL ) <= 0 ) {
		ExportJK2TurretEffects( base );
		if ( fileSystem->ReadFile( "def/turret_effects.def", NULL ) <= 0 ) {
			return;
		}
	}
	const char *const mesh		 = "models/map_objects/imp_mine/turret_canon.glm";
	const char *const skeleton	 = "models/map_objects/imp_mine/turret_cannon.gla";
	const char *const stem		 = "base_ceiling_turret";
	const char *const damaged	 = "base_ceiling_turret_damage";
	const char *const glowShader = "models/map_objects/imp_mine/turret_cannon_base";
	const idStr		  descriptor = "def/base_ceiling_turret.def";
	if ( fileSystem->ReadFile( descriptor, NULL ) >= 0 || fileSystem->ReadFile( descriptor + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 ceiling turret bundle already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr>		 owned;
	skeletalAttachment_t muzzle = { };
	muzzle.tagName				= "*flash03";
	ExportSkeletal( base, mesh, skeleton, stem, NULL, NULL, "-", 0.0f, false, &owned, &muzzle, NULL, glowShader );
	bool	  success	= owned.Num( ) > 0;
	const int idle[ 3 ] = { 0, 1, 24 };
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, "base_ceiling_turret_idle", idle, NULL, NULL, 0.0f, false, &owned );
		success = owned.Num( ) > before;
	}
	if ( success ) {
		success = ExportStaticMd3( base, "models/map_objects/imp_mine/turret_damage.md3", damaged, &owned, glowShader );
	}
	const char *const sourceSounds[] = { "sound/chars/turret/startup.mp3", "sound/chars/turret/shutdown.mp3",
										 "sound/chars/turret/ping.mp3", "sound/chars/turret/move.wav" };
	const char *const outputSounds[] = { "sound/jk2/ceiling_turret_startup.wav",
										 "sound/jk2/ceiling_turret_shutdown.wav", "sound/jk2/ceiling_turret_ping.wav",
										 "sound/jk2/ceiling_turret_move.wav" };
	uint64_t outputBudget = 4u * 1024u * 1024u;
	uint64_t workBudget	  = bspSettings_t( ).maximumReferences;
	for ( int i = 0; i < 4 && success; ++i ) {
		assetReference_t reference;
		success =
			ResolveIcarusSound( assets, sourceSounds[ i ], reference ) &&
			ExportResolvedSound( assets, reference, outputSounds[ i ], 1024u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			owned.Append( outputSounds[ i ] );
		}
	}
	if ( success ) {
		idStr definition = "model base_ceiling_turret_model\n{\nmesh models/jk2/base_ceiling_turret.md5mesh\n"
						   "anim idle models/jk2/base_ceiling_turret_idle.md5anim\n}\n"
						   "entityDef ceiling_turret\n{\n\"spawnclass\" \"jkxCeilingTurret\"\n"
						   "\"model\" \"base_ceiling_turret_model\"\n\"mins\" \"-10 -10 -30\"\n\"maxs\" \"10 10 0\"\n"
						   "\"def_projectile\" \"ceiling_turret_projectile\"\n\"health\" \"100\"\n"
						   "\"turret_damaged_model\" \"models/jk2/base_ceiling_turret_damage.lwo\"\n"
						   "\"snd_startup\" \"ceiling_turret_startup\"\n\"snd_shutdown\" \"ceiling_turret_shutdown\"\n"
						   "\"snd_ping\" \"ceiling_turret_ping\"\n\"snd_move\" \"ceiling_turret_move\"\n"
						   "\"def_turret_splash\" \"ceiling_turret_splash\"\n";
		char tag[ 512 ];
		idStr::snPrintf( tag, sizeof( tag ),
						 "\"turret_muzzle_joint\" \"%s\"\n\"turret_muzzle_offset\" \"%.9g %.9g %.9g\"\n}\n",
						 muzzle.joint.c_str( ), muzzle.offset.x, muzzle.offset.y, muzzle.offset.z );
		definition += tag;
		definition += "entityDef ceiling_turret_projectile\n{\n\"inherit\" "
					  "\"ceiling_retail_projectile\"\n\"shield_reflectable\" \"1\"\n"
					  "\"def_damage\" \"ceiling_turret_damage\"\n\"velocity\" \"1100 0 0\"\n"
					  "\"mins\" \"-1.5 -1.5 -1.5\"\n\"maxs\" \"1.5 1.5 1.5\"\n"
					  "\"clipmask_rendermodel\" \"0\"\n\"impact_gib\" \"0\"\n\"push\" \"0\"\n}\n"
					  "entityDef ceiling_turret_damage\n{\n\"inherit\" \"damage_blaster\"\n"
					  "\"damage\" \"5\"\n\"knockback\" \"0\"\n\"noDifficultyScale\" \"1\"\n\"noDynamicProtection\" "
					  "\"1\"\n\"filter_heavy\" \"1\"\n}\n"
					  "entityDef ceiling_turret_splash\n{\n\"damage\" \"10\"\n\"radius\" \"25\"\n"
					  "\"push\" \"0\"\n\"knockback\" \"0\"\n\"noDifficultyScale\" \"1\"\n"
					  "\"noDynamicProtection\" \"1\"\n}\n";
		const char *soundShader =
			"ceiling_turret_startup\n{\nsound/jk2/ceiling_turret_startup.wav\n}\n"
			"ceiling_turret_shutdown\n{\nsound/jk2/ceiling_turret_shutdown.wav\n}\n"
			"ceiling_turret_ping\n{\nsound/jk2/ceiling_turret_ping.wav\n}\n"
			"ceiling_turret_move\n{\nlooping\nnoRandomStart\nsound/jk2/ceiling_turret_move.wav\n}\n";
		const idStr soundDecl = "sound/ceiling_turret.sndshd";
		if ( PublishGeneratedFile( soundDecl, soundShader, strlen( soundShader ) ) ) {
			owned.Append( soundDecl );
			if ( PublishGeneratedFile( descriptor, definition.c_str( ), definition.Length( ) ) ) {
				common->Printf(
					"jkxQ3Convert: exported JK2 Base ceiling turret mesh, muzzle, damage model and sounds\n" );
				return;
			}
		}
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 Base ceiling turret export failed; incomplete owned outputs removed" );
}

static void ExportJK2CrystalBreak( const char *base ) {
	const idStr effectPath = "effects/jk2/base_crystal_break.fx";
	if ( fileSystem->ReadFile( effectPath, NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 crystal break bundle already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr>	  owned;
	const char *const soundInputs[]	 = { "sound/weapons/explosions/glassbreak1.wav",
										 "sound/weapons/explosions/cargoexplode.wav" };
	const char *const soundOutputs[] = { "sound/jk2/crystal_glassbreak.wav", "sound/jk2/crystal_cargoexplode.wav" };
	uint64_t		  outputBudget	 = 512u * 1024u;
	uint64_t		  workBudget	 = bspSettings_t( ).maximumReferences;
	bool			  success		 = true;
	for ( int i = 0; i < 2 && success; ++i ) {
		assetReference_t reference;
		success = assets.Find( soundInputs[ i ], reference ) &&
				  ExportResolvedSound( assets, reference, soundOutputs[ i ], 128u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			owned.Append( soundOutputs[ i ] );
		}
	}
	const char *const imageInputs[]	 = { "gfx/misc/small_glass1.jpg", "gfx/misc/small_glass2.jpg" };
	const char *const imageOutputs[] = { "textures/jk2/crystal_glass1.jpg", "textures/jk2/crystal_glass2.jpg" };
	for ( int i = 0; i < 2 && success; ++i ) {
		const idStr			  output = imageOutputs[ i ];
		assetReference_t	  reference;
		idList<byte>		  bytes;
		idList<byte>		  pixels;
		int					  width;
		int					  height;
		imageDecodeSettings_t limits;
		limits.memoryLimit		= 256u * 1024u;
		limits.maximumDimension = 128;
		limits.maximumPixels	= 128u * 128u;
		imageDecodeDiagnostic_t diagnostic;
		success = fileSystem->ReadFile( output, NULL ) < 0 && fileSystem->ReadFile( output + ".pending", NULL ) < 0 &&
				  assets.Find( imageInputs[ i ], reference ) && assets.Read( reference, bytes, 16u * 1024u ) &&
				  R_DecodeJpegMemory( bytes.Ptr( ), bytes.Num( ), pixels, width, height, limits, diagnostic ) &&
				  PublishGeneratedFile( output, bytes.Ptr( ), bytes.Num( ) );
		if ( success ) {
			owned.Append( output );
		}
	}
	const idStr materialPath = "materials/jk2/base_crystal_break.mtr";
	const char	materials[]	 = "jkx/crystal/glass1\n{\ntranslucent\nnoShadows\ntwoSided\n{\nblend add\n"
							   "map textures/jk2/crystal_glass1.jpg\nclamp\nvertexColor\n}\n}\n"
							   "jkx/crystal/glass2\n{\ntranslucent\nnoShadows\ntwoSided\n{\nblend add\n"
							   "map textures/jk2/crystal_glass2.jpg\nclamp\nvertexColor\n}\n}\n";
	const char	effect[]	 = "effect effects/jk2/base_crystal_break\n{\n"
							   "sound \"glass\"\n{\nsoundShader \"sound/jk2/crystal_glassbreak\"\n}\n"
							   "sound \"cargo\"\n{\nsoundShader \"sound/jk2/crystal_cargoexplode\"\n}\n"
							   "spawner \"glass1\"\n{\ncount 1,1\nsprite\n{\nduration 0.25,0.40\nblend add\n"
							   "material \"jkx/crystal/glass1\"\nstart { size { point 12,12 } fade { point 0.5 } }\n"
							   "motion { size { envelope linear } fade { envelope linear } }\n"
							   "end { size { point 27,27 } fade { point 0 } }\n}\n}\n"
							   "spawner \"glass2\"\n{\ncount 1,1\nsprite\n{\nduration 0.35,0.55\nblend add\n"
							   "material \"jkx/crystal/glass2\"\nstart { size { point 6,6 } fade { point 0.5 } }\n"
							   "motion { size { envelope linear } fade { envelope linear } }\n"
							   "end { size { point 20,20 } fade { point 0 } }\n}\n}\n}\n";
	if ( success && fileSystem->ReadFile( materialPath, NULL ) < 0 &&
		 fileSystem->ReadFile( materialPath + ".pending", NULL ) < 0 &&
		 fileSystem->ReadFile( effectPath + ".pending", NULL ) < 0 &&
		 PublishGeneratedFile( materialPath, materials, sizeof( materials ) - 1 ) ) {
		owned.Append( materialPath );
		if ( PublishGeneratedFile( effectPath, effect, sizeof( effect ) - 1 ) ) {
			common->Printf( "jkxQ3Convert: exported authored JK2 crystal break audio and native glass sprites\n" );
			return;
		}
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 crystal break effect export failed" );
}

static void ExportJK2BaseTubeEffects( const char *base ) {
	const idStr image		= "textures/jk2/base_tube_flare.jpg";
	const idStr material	= "materials/jk2/base_tubes.mtr";
	const idStr outputs[]	= { image,
								material,
								"effects/jk2/base_tube1.fx",
								"effects/jk2/base_tube2.fx",
								"effects/jk2/base_tube3.fx",
								"effects/jk2/base_tube_burst.fx" };
	const int	outputCount = sizeof( outputs ) / sizeof( outputs[ 0 ] );
	for ( int i = 0; i < outputCount; ++i ) {
		if ( fileSystem->ReadFile( outputs[ i ], NULL ) >= 0 ||
			 fileSystem->ReadFile( outputs[ i ] + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: tube effect bundle output already exists" );
			return;
		}
	}
	assetSet_t			  assets;
	assetReference_t	  source;
	idList<unsigned char> bytes;
	if ( !OpenSources( base, assets ) || !assets.Find( "gfx/effects/whiteflare.jpg", source ) ||
		 !assets.Read( source, bytes, 1024u * 1024u ) ) {
		common->Warning( "jkxQ3Convert: missing retail tube flare image" );
		return;
	}
	static const char materialText[] = "jkx/tubes/flare\n{\ntranslucent\nnoShadows\ntwoSided\n"
									   "{\nblend add\nmap textures/jk2/base_tube_flare.jpg\nclamp\nvertexColor\n}\n}\n";
	// Retain the authored line extents and four offsets. Native linear envelopes
	// approximate Raven's wave animation.
	const int starts[]			= { 0, -8, -18 };
	const int lengths[]			= { 50, 66, 86 };
	const int offsets[ 4 ][ 2 ] = { { 8, 0 }, { -8, 0 }, { 0, -8 }, { 0, 8 } };
	idStr	  effectTexts[ 3 ];
	for ( int i = 0; i < 3; ++i ) {
		idStr	   &effectText = effectTexts[ i ];
		const char *tint = i == 0 ? "1,1,1" : "0.35,0.8,1";
		effectText += va( "effect effects/jk2/base_tube%d\n{\nsize 128\n", i + 1 );
		for ( int j = 0; j < 4; ++j ) {
			const int y = offsets[ j ][ 0 ];
			const int z = offsets[ j ][ 1 ];
			effectText += va( "spawner \"line%d\" { count 1,1\n"
							  "line { duration 0.5,0.5 blend add material \"jkx/tubes/flare\"\n"
							  "start { position { point %d,%d,%d } length { point %d,0,0 } size { point %d }"
							  " tint { point %s } fade { point 0.8 } }\n"
							  "motion { fade { envelope linear } } end { fade { point 0.25 } }\n}\n}\n",
							  j, starts[ i ], y, z, lengths[ i ], i + 2, tint );
			const int center = starts[ i ] + lengths[ i ] / 2;
			effectText +=
				va( "spawner \"flare%d\" { count 1,1\n"
					"sprite { duration 0.5,0.5 blend add material \"jkx/tubes/flare\"\n"
					"start { position { point %d,%d,%d } size { point %d,%d } tint { point %s } fade { point 0.8 } }\n"
					"motion { fade { envelope linear } } end { fade { point 0.25 } }\n}\n}\n",
					j, center, y, z, 6 + i * 4, 6 + i * 4, tint );
		}
		effectText += "}\n";
	}
	static const char burstText[] =
		"effect effects/jk2/base_tube_burst\n{\nsize 448\n"
		"spawner \"trails\" { count 30,30\n"
		"line { duration 1,1.5 blend add material \"jkx/tubes/flare\" gravity 0.19,0.57\n"
		"start { velocity { box 180,-80,-80,350,80,80 } length { box 9,0,0,14,0,0 }"
		" size { box 0.5,1 } tint { point 0.5,0.65,1 } fade { point 0.8 } }\n"
		"motion { size { envelope linear } length { envelope linear } fade { envelope linear } }\n"
		"end { length { point 1,0,0 } size { point 0.2 } fade { point 0 } }\n}\n}\n"
		"spawner \"flare\" { count 6,6\n"
		"sprite { duration 0.15,0.3 blend add material \"jkx/tubes/flare\"\n"
		"start { velocity { box 40,-35,-35,100,35,35 } size { box 4,4,8,8 }"
		" tint { point 0.35,0.8,1 } fade { point 0.8 } }\n"
		"motion { fade { envelope linear } } end { fade { point 0 } }\n}\n}\n}\n";
	const void *data[] = {
		bytes.Ptr( ), materialText, effectTexts[ 0 ].c_str( ), effectTexts[ 1 ].c_str( ), effectTexts[ 2 ].c_str( ),
		burstText };
	const int sizes[] = { bytes.Num( ),
						  sizeof( materialText ) - 1,
						  effectTexts[ 0 ].Length( ),
						  effectTexts[ 1 ].Length( ),
						  effectTexts[ 2 ].Length( ),
						  sizeof( burstText ) - 1 };
	int		  written = 0;
	while ( written < outputCount && PublishGeneratedFile( outputs[ written ], data[ written ], sizes[ written ] ) ) {
		++written;
	}
	bool valid = written == outputCount && DeclManager_RegisterFile( material, DECL_MATERIAL );
	for ( int i = 2; valid && i < outputCount; ++i ) {
		idStr name = outputs[ i ];
		name.StripFileExtension( );
		const idDecl *decl = DeclManager_RegisterFile( outputs[ i ], DECL_EFFECT )
								 ? declManager->FindType( DECL_EFFECT, name, false )
								 : NULL;
		valid = decl != NULL && decl->GetState( ) != DS_DEFAULTED;
	}
	if ( !valid ) {
		for ( int i = 0; i < written; ++i ) {
			fileSystem->RemoveFileChecked( outputs[ i ] );
		}
		common->Warning( "jkxQ3Convert: cannot publish native tube effect bundle" );
		return;
	}
	common->Printf( "jkxQ3Convert: exported three native JK2 Base tube stages and spark burst\n" );
}

static void ExportJK2PostFuelJets( const char *base ) {
	const idStr material	= "materials/jk2/post_fuel_jet.mtr";
	const idStr effect		= "effects/jk2/post_fuel_jet.fx";
	const idStr largeEffect = "effects/jk2/post_fuel_jet_large.fx";
	const idStr outputs[]	= { "textures/jk2/post_fire2.jpg",
								"textures/jk2/post_fire3.jpg",
								"textures/jk2/post_fire4.jpg",
								material,
								effect,
								largeEffect };
	for ( int i = 0; i < 6; ++i ) {
		if ( fileSystem->ReadFile( outputs[ i ], NULL ) >= 0 ||
			 fileSystem->ReadFile( outputs[ i ] + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: fuel jet bundle output already exists" );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idStr materialText;
	idStr effectText[ 2 ] = {
		"effect effects/jk2/post_fuel_jet\n{\nsize 96\n",
		"effect effects/jk2/post_fuel_jet_large\n{\nsize 128\n",
	};
	int written = 0;
	for ( ; written < 3; ++written ) {
		const int			  frame = written + 2;
		assetReference_t	  source;
		idList<unsigned char> bytes;
		if ( !assets.Find( va( "gfx/effects/fire%d.jpg", frame ), source ) ||
			 !assets.Read( source, bytes, 1024u * 1024u ) ||
			 !PublishGeneratedFile( outputs[ written ], bytes.Ptr( ), bytes.Num( ) ) ) {
			break;
		}
		materialText += va( "jkx/fuel/fire%d\n{\ntranslucent\nnoShadows\ntwoSided\n"
							"{\nblend add\nmap %s\nclamp\nvertexColor\n}\n}\n",
							frame, outputs[ written ].c_str( ) );
		for ( int profile = 0; profile < 2; ++profile ) {
			const bool	large	= profile == 1;
			const int	count	= large ? ( written == 0 ? 34 : 33 ) : ( written == 0 ? 29 : 28 );
			const char *life	= large ? "0.4,0.4" : "0.1,0.15";
			const char *endSize = large ? "8,8,20,20" : "6,6,10,10";
			effectText[ profile ] +=
				va( "emitter \"jet%d\" { duration 0.6,0.6 count %d,%d\n"
					"sprite { duration %s blend add material \"jkx/fuel/fire%d\"\n"
					"start { position { box -1,-1,-1,1,1,1 } velocity { box 120,-10,-10,190,10,10 } "
					"size { box 2,2,3,3 } tint { line 0,0,0.7333,0.1255,0.1255,1 } fade { point 1 } }\n"
					"motion { size { envelope linear } tint { envelope linear } fade { envelope linear } }\n"
					"end { size { box %s } tint { line 1,1,1,0.9569,0.702,0.4667 } fade { point 0 } }\n"
					"}\n}\n",
					frame, count, count, life, frame, endSize );
		}
	}
	if ( written == 3 && PublishGeneratedFile( material, materialText.c_str( ), materialText.Length( ) ) ) {
		++written;
		for ( int profile = 0; profile < 2; ++profile ) {
			effectText[ profile ] += "}\n";
			if ( !PublishGeneratedFile( outputs[ written ], effectText[ profile ].c_str( ),
										effectText[ profile ].Length( ) ) ) {
				break;
			}
			++written;
		}
	}
	if ( written == 6 && DeclManager_RegisterFile( material, DECL_MATERIAL ) &&
		 DeclManager_RegisterFile( effect, DECL_EFFECT ) && DeclManager_RegisterFile( largeEffect, DECL_EFFECT ) &&
		 declManager->FindType( DECL_EFFECT, "effects/jk2/post_fuel_jet", false ) != NULL &&
		 declManager->FindType( DECL_EFFECT, "effects/jk2/post_fuel_jet_large", false ) != NULL ) {
		common->Printf( "jkxQ3Convert: exported native small and large Post fuel jet effects\n" );
		return;
	}
	for ( int i = 0; i < written; ++i ) {
		fileSystem->RemoveFileChecked( outputs[ i ] );
	}
	common->Warning( "jkxQ3Convert: cannot publish Post fuel jet bundle" );
}

static void ExportJK2PostFuelSmoke( const char *base ) {
	const idStr				 material  = "materials/jk2/post_fuel_smoke.mtr";
	const idStr				 effect	   = "effects/jk2/post_fuel_smoke.fx";
	const idStr				 outputs[] = { "textures/jk2/post_fuel_smoke_1.tga", "textures/jk2/post_fuel_smoke_2.tga",
										   "textures/jk2/post_fuel_smoke_3.tga", material, effect };
	static const char *const sourceImages[] = { "gfx/effects/alpha_smoke.tga", "gfx/effects/alpha_smoke2.tga",
												"gfx/effects/black_smoke2.tga" };
	constexpr int			 imageCount		= 3;
	constexpr int			 outputCount	= imageCount + 2;
	for ( int i = 0; i < outputCount; ++i ) {
		if ( fileSystem->ReadFile( outputs[ i ], NULL ) >= 0 ||
			 fileSystem->ReadFile( outputs[ i ] + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: Post fuel smoke bundle output already exists" );
			return;
		}
	}
	assetSet_t			  assets;
	idList<unsigned char> images[ imageCount ];
	if ( !OpenSources( base, assets ) ) {
		common->Warning( "jkxQ3Convert: cannot open retail Post fuel smoke sources" );
		return;
	}
	for ( int i = 0; i < imageCount; ++i ) {
		assetReference_t source;
		if ( !assets.Find( sourceImages[ i ], source ) || !assets.Read( source, images[ i ], 1024u * 1024u ) ) {
			common->Warning( "jkxQ3Convert: missing retail Post fuel smoke image '%s'", sourceImages[ i ] );
			return;
		}
	}
	idStr materialText;
	idStr effectText = "effect effects/jk2/post_fuel_smoke\n{\nsize 512\n";
	for ( int i = 0; i < imageCount; ++i ) {
		const idStr name = va( "jkx/post/fuel_smoke_%d", i + 1 );
		materialText += va( "%s\n{\ntranslucent\nnoShadows\ntwoSided\n"
							"{\nblend blend\nmap %s\nclamp\nvertexColor\n}\n}\n",
							name.c_str( ), outputs[ i ].c_str( ) );
		// Both source aim vectors are (4,-28,-4). Approximate world-up drift in that local basis.
		// Separate emitters use each source texture. Lower alpha offsets three fixed sprites per pulse.
		effectText += va( "emitter \"smoke_%d\" { duration 0.2,0.2 count 1,1\n"
						  "sprite { duration 5,6.5 material \"%s\"\n"
						  "start { position { box 0,-32,-32,8,32,32 } velocity { box -19,-12,40,5,12,64 } "
						  "acceleration { box -4,-2,10,0,2,18 } rotate { box 0,1 } "
						  "size { box 2,2,3,3 } fade { point 0.67 } "
						  "tint { box 0.1529,0.1529,0.1529,0.4667,0.4706,0.3804 } }\n"
						  "motion { size { envelope linear } fade { envelope linear } tint { envelope linear } }\n"
						  "end { size { box 80,80,90,90 } fade { point 0 } "
						  "tint { box 0.8549,0.8902,0.9137,1,1,1 } }\n}\n}\n",
						  i + 1, name.c_str( ) );
	}
	effectText += "}\n";
	const void *data[]	  = { images[ 0 ].Ptr( ), images[ 1 ].Ptr( ), images[ 2 ].Ptr( ), materialText.c_str( ),
							  effectText.c_str( ) };
	const int	lengths[] = { images[ 0 ].Num( ), images[ 1 ].Num( ), images[ 2 ].Num( ), materialText.Length( ),
							  effectText.Length( ) };
	int			written	  = 0;
	for ( ; written < outputCount; ++written ) {
		if ( !PublishGeneratedFile( outputs[ written ], data[ written ], lengths[ written ] ) ) {
			break;
		}
	}
	if ( written == outputCount && DeclManager_RegisterFile( material, DECL_MATERIAL ) &&
		 DeclManager_RegisterFile( effect, DECL_EFFECT ) &&
		 declManager->FindType( DECL_EFFECT, "effects/jk2/post_fuel_smoke", false ) != NULL ) {
		common->Printf( "jkxQ3Convert: exported native Post fuel smoke effect\n" );
		return;
	}
	for ( int i = 0; i < written; ++i ) {
		fileSystem->RemoveFileChecked( outputs[ i ] );
	}
	common->Warning( "jkxQ3Convert: cannot publish Post fuel smoke bundle" );
}

static void ExportJK2PostGeneratorTrail( const char *base ) {
	const idStr effect = "effects/jk2/post_generator_trail.fx";
	const char	payload[] =
		"effect effects/jk2/post_generator_trail\n{\nsize 512\n"
		"spawner \"fireball\" { count 1,1 sprite { duration 0.8,1.4 blend add "
		"material \"jkx/post/hall_trail_1\" "
		"start { position { box -10,-10,-10,10,10,10 } velocity { box 0,0,0,20,0,0 } "
		"rotate { box 0,1 } size { line 25,25,30,30 } fade { line 0.7,1 } } "
		"motion { size { envelope fast_in_slow_out } fade { envelope linear } } "
		"end { size { line 85,85,100,100 } fade { point 0 } } } }\n"
		"spawner \"smoke\" { start 0.8,1 count 1,1 sprite { duration 1,3 blend add "
		"material \"jkx/post/hall_trail_3\" gravity -0.014,-0.001 "
		"start { position { box -20,-25,-25,0,25,25 } rotate { box 0,1 } "
		"size { line 15,15,20,20 } fade { point 0.4 } } "
		"motion { size { envelope linear } fade { envelope fast_in_slow_out } } "
		"end { size { line 60,60,90,90 } fade { point 0 } } } }\n"
		"light \"flash\" { light { duration 0.001,0.02 material \"lights/defaultPointLight\" "
		"start { size { line 60,60,60,140,140,140 } tint { point 1,1,1 } } } }\n"
		"shake \"local_shake\" { duration 0.05,0.05 scale 2 attenuateEmitter attenuation 0,800 }\n}\n";
	if ( fileSystem->ReadFile( effect, NULL ) < 0 && PublishGeneratedFile( effect, payload, sizeof( payload ) - 1 ) ) {
		DeclManager_RegisterFile( effect, DECL_EFFECT );
	}
}

static void ExportJK2PostHallTrail( const char *base ) {
	ExportJK2PostGeneratorTrail( base );
	static const char *const sourceImages[] = { "gfx/misc/exp02_2.jpg", "gfx/misc/exp02_3.jpg", "gfx/misc/steam.jpg" };
	const idStr				 material		= "materials/jk2/post_hall_trail.mtr";
	const idStr				 effect			= "effects/jk2/post_hall_trail.fx";
	const idStr outputs[] = { "textures/jk2/post_hall_trail_glow_1.jpg", "textures/jk2/post_hall_trail_glow_2.jpg",
							  "textures/jk2/post_hall_trail_steam.jpg", material, effect };
	constexpr int			 imageCount		= 3;
	constexpr int			 outputCount	= imageCount + 2;
	for ( int i = 0; i < outputCount; ++i ) {
		if ( fileSystem->ReadFile( outputs[ i ], NULL ) >= 0 ||
			 fileSystem->ReadFile( outputs[ i ] + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: Post hall trail bundle output already exists" );
			return;
		}
	}
	assetSet_t			  assets;
	idList<unsigned char> images[ imageCount ];
	if ( !OpenSources( base, assets ) ) {
		common->Warning( "jkxQ3Convert: cannot open retail Post hall trail sources" );
		return;
	}
	// Raven's default env/exp_trail_comp has two glow shaders, steam, light and camera shake.
	// The effect and #1770 have no sound component or sound set.
	for ( int i = 0; i < imageCount; ++i ) {
		assetReference_t source;
		if ( !assets.Find( sourceImages[ i ], source ) || !assets.Read( source, images[ i ], 1024u * 1024u ) ) {
			common->Warning( "jkxQ3Convert: missing retail Post hall trail image '%s'", sourceImages[ i ] );
			return;
		}
	}
	idStr materialText;
	idStr effectText = "effect effects/jk2/post_hall_trail\n{\nsize 512\n";
	for ( int i = 0; i < imageCount; ++i ) {
		const idStr name = va( "jkx/post/hall_trail_%d", i + 1 );
		materialText += va( "%s\n{\ntranslucent\nnoShadows\ntwoSided\n"
							"{\nblend add\nmap %s\nclamp\nvertexColor\n}\n}\n",
							name.c_str( ), outputs[ i ].c_str( ) );
		if ( i == 2 ) {
			effectText += va( "spawner \"lingering_smoke\" { start 0.5,0.5 count 1,2\n"
							  "sprite { duration 0.5,1.5 blend add material \"%s\" gravity -0.014,-0.001\n"
							  "start { position { box -20,-25,-25,0,25,25 } velocity { box 0,-10,-10,0,10,10 } "
							  "acceleration { box -4,-8,-8,4,8,8 } rotate { box 0,1 } "
							  "size { line 25,25,30,30 } fade { point 0.4 } "
							  "tint { box 0.9882,0.9098,0.7882,1,1,0.8078 } }\n"
							  "motion { size { envelope linear } fade { envelope fast_in_slow_out } }\n"
							  "end { size { line 45,45,65,65 } fade { point 0 } }\n}\n}\n",
							  name.c_str( ) );
			continue;
		}
		effectText += va( "emitter \"orange_glow_%d\" { duration 0.15,0.15 count %s\n"
						  "sprite { duration 0.4,0.6 blend add material \"%s\"\n"
						  "start { position { box -20,-20,-20,0,20,20 } rotate { box 0,1 } "
						  "size { line 5,5,10,10 } fade { point 1 } }\n"
						  "motion { size { envelope fast_in_slow_out } fade { envelope linear } }\n"
						  "end { size { line 40,40,60,60 } fade { point 0 } }\n}\n}\n",
						  i + 1, i == 0 ? "2,2" : "1,2", name.c_str( ) );
	}
	effectText += "light \"flash\" { light { duration 0.001,0.02 material \"lights/defaultPointLight\"\n"
				  "start { size { line 60,60,60,140,140,140 } tint { point 1,1,1 } }\n}\n}\n"
				  "shake \"local_shake\" { duration 0.05,0.05 scale 2 attenuateEmitter attenuation 0,200 }\n}\n";
	const void *data[]	  = { images[ 0 ].Ptr( ), images[ 1 ].Ptr( ), images[ 2 ].Ptr( ), materialText.c_str( ),
							  effectText.c_str( ) };
	const int	lengths[] = { images[ 0 ].Num( ), images[ 1 ].Num( ), images[ 2 ].Num( ), materialText.Length( ),
							  effectText.Length( ) };
	int			written	  = 0;
	for ( ; written < outputCount; ++written ) {
		if ( !PublishGeneratedFile( outputs[ written ], data[ written ], lengths[ written ] ) ) {
			break;
		}
	}
	if ( written == outputCount && DeclManager_RegisterFile( material, DECL_MATERIAL ) &&
		 DeclManager_RegisterFile( effect, DECL_EFFECT ) ) {
		const idDecl *decl = declManager->FindType( DECL_EFFECT, "effects/jk2/post_hall_trail", false );
		if ( decl != NULL && decl->GetState( ) != DS_DEFAULTED ) {
			common->Printf( "jkxQ3Convert: exported native Post hall trail effect\n" );
			return;
		}
	}
	for ( int i = 0; i < written; ++i ) {
		fileSystem->RemoveFileChecked( outputs[ i ] );
	}
	common->Warning( "jkxQ3Convert: cannot publish Post hall trail bundle" );
}

static void ExportJK2PostHallSteam( const char *base ) {
	const idStr image	  = "textures/jk2/post_hall_steam.jpg";
	const idStr material  = "materials/jk2/post_hall_steam.mtr";
	const idStr effect	  = "effects/jk2/post_hall_steam.fx";
	const idStr outputs[] = { image, material, effect };
	for ( int i = 0; i < 3; ++i ) {
		if ( fileSystem->ReadFile( outputs[ i ], NULL ) >= 0 ||
			 fileSystem->ReadFile( outputs[ i ] + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: Post hall steam bundle output already exists" );
			return;
		}
	}
	assetSet_t			  assets;
	assetReference_t	  source;
	idList<unsigned char> bytes;
	if ( !OpenSources( base, assets ) || !assets.Find( "gfx/misc/steam.jpg", source ) ||
		 !assets.Read( source, bytes, 1024u * 1024u ) ) {
		common->Warning( "jkxQ3Convert: missing retail hall steam image" );
		return;
	}
	static const char materialText[] = "jkx/hall/steam\n{\ntranslucent\nnoShadows\ntwoSided\n"
									   "{\nblend add\nmap textures/jk2/post_hall_steam.jpg\nclamp\nvertexColor\n}\n}\n";
	// The native emitter distributes five sprites over 200 ms. Raven jitters their starts within 100 ms.
	static const char effectText[] =
		"effect effects/jk2/post_hall_steam\n{\nsize 128\n"
		"emitter \"steam\" { duration 0.2,0.2 count 5,5\n"
		"sprite { duration 0.6,0.9 blend add material \"jkx/hall/steam\" gravity 0.011,0.023\n"
		"start { velocity { box 75,-12,-12,100,12,12 } size { box 8,8,12,12 } fade { box 0.3,0.4 } }\n"
		"motion { size { envelope linear } fade { envelope linear } }\n"
		"end { size { box 12,12,24,24 } fade { point 0 } }\n}\n}\n}\n";
	const void *data[]	  = { bytes.Ptr( ), materialText, effectText };
	const int	lengths[] = { bytes.Num( ), sizeof( materialText ) - 1, sizeof( effectText ) - 1 };
	int			written	  = 0;
	for ( ; written < 3; ++written ) {
		if ( !PublishGeneratedFile( outputs[ written ], data[ written ], lengths[ written ] ) ) {
			break;
		}
	}
	if ( written == 3 && DeclManager_RegisterFile( material, DECL_MATERIAL ) &&
		 DeclManager_RegisterFile( effect, DECL_EFFECT ) &&
		 declManager->FindType( DECL_EFFECT, "effects/jk2/post_hall_steam", false ) != NULL ) {
		common->Printf( "jkxQ3Convert: exported native Post hall steam effect\n" );
		return;
	}
	for ( int i = 0; i < written; ++i ) {
		fileSystem->RemoveFileChecked( outputs[ i ] );
	}
	common->Warning( "jkxQ3Convert: cannot publish Post hall steam bundle" );
}

static void ExportJK2BaseCoolantSteam( const char *base ) {
	const idStr image		= "textures/jk2/base_coolant_steam.jpg";
	const idStr material	= "materials/jk2/base_coolant_steam.mtr";
	const idStr fogFile		= "effects/jk2/base_coolant.fx";
	const idStr jetFile		= "effects/jk2/base_pressurized_steam.fx";
	const idStr outputs[]	= { image, material, fogFile, jetFile };
	const int	outputCount = sizeof( outputs ) / sizeof( outputs[ 0 ] );
	for ( int i = 0; i < outputCount; ++i ) {
		if ( fileSystem->ReadFile( outputs[ i ], NULL ) >= 0 ||
			 fileSystem->ReadFile( outputs[ i ] + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: coolant steam bundle output already exists" );
			return;
		}
	}
	assetSet_t			  assets;
	assetReference_t	  source;
	idList<unsigned char> bytes;
	if ( !OpenSources( base, assets ) || !assets.Find( "gfx/misc/steam.jpg", source ) ||
		 !assets.Read( source, bytes, 1024u * 1024u ) ) {
		common->Warning( "jkxQ3Convert: missing retail coolant steam image" );
		return;
	}
	static const char materialText[] =
		"jkx/coolant/steam\n{\ntranslucent\nnoShadows\ntwoSided\n"
		"{\nblend add\nmap textures/jk2/base_coolant_steam.jpg\nclamp\nvertexColor\n}\n}\n";
	// Raven's particle settings map to native BSE sprite envelopes. BSE
	// distributes particles over the emitter period instead of using Raven jitter.
	static const char fogText[] =
		"effect effects/jk2/base_coolant\n{\nsize 160\n"
		"emitter \"steam\" { duration 1,1 count 6,8\n"
		"sprite { duration 0.4,0.6 blend add material \"jkx/coolant/steam\" gravity 0.19,0.38\n"
		"start { velocity { box 80,-40,0,100,40,0 } size { box 6,6,12,12 } fade { box 0.4,0.6 } }\n"
		"motion { size { envelope linear } fade { envelope linear } }\n"
		"end { size { box 24,24,36,36 } fade { point 0 } }\n}\n}\n}\n";
	static const char jetText[] =
		"effect effects/jk2/base_pressurized_steam\n{\nsize 224\n"
		"emitter \"steam\" { duration 0.15,0.15 count 12,12\n"
		"sprite { duration 0.6,0.9 blend add material \"jkx/coolant/steam\" gravity -0.023,-0.011\n"
		"start { velocity { box 100,-24,-24,200,24,24 } size { box 10,10,16,16 } fade { box 0.4,0.6 } }\n"
		"motion { size { envelope linear } fade { envelope linear } }\n"
		"end { size { box 24,24,32,32 } fade { point 0 } }\n}\n}\n}\n";
	const void *data[]	  = { bytes.Ptr( ), materialText, fogText, jetText };
	const int	lengths[] = { bytes.Num( ), sizeof( materialText ) - 1, sizeof( fogText ) - 1, sizeof( jetText ) - 1 };
	for ( int i = 0; i < outputCount; ++i ) {
		if ( !PublishGeneratedFile( outputs[ i ], data[ i ], lengths[ i ] ) ) {
			for ( int written = 0; written < i; ++written ) {
				fileSystem->RemoveFileChecked( outputs[ written ] );
			}
			common->Warning( "jkxQ3Convert: cannot publish coolant steam bundle" );
			return;
		}
	}
	const bool	  registered = DeclManager_RegisterFile( material, DECL_MATERIAL ) &&
							   DeclManager_RegisterFile( fogFile, DECL_EFFECT ) &&
							   DeclManager_RegisterFile( jetFile, DECL_EFFECT );
	const idDecl *fog = registered ? declManager->FindType( DECL_EFFECT, "effects/jk2/base_coolant", false ) : NULL;
	const idDecl *jet =
		registered ? declManager->FindType( DECL_EFFECT, "effects/jk2/base_pressurized_steam", false ) : NULL;
	if ( fog == NULL || jet == NULL || fog->GetState( ) == DS_DEFAULTED || jet->GetState( ) == DS_DEFAULTED ) {
		for ( int i = 0; i < outputCount; ++i ) {
			fileSystem->RemoveFileChecked( outputs[ i ] );
		}
		common->Warning( "jkxQ3Convert: native coolant steam effects did not parse" );
		return;
	}
	common->Printf( "jkxQ3Convert: exported retail coolant steam image and two native effects\n" );
}

static void ExportJK2BaseTripMine( const char *base ) {
	const idStr descriptor = "def/base_tripmine.def";
	if ( fileSystem->ReadFile( descriptor, NULL ) >= 0 || fileSystem->ReadFile( descriptor + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 Base tripmine bundle already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	ExportSkeletal( base, "models/weapons2/laser_trap/laser_trap_w.glm", "*default", "base_tripmine", NULL, NULL, "-",
					0.0f, false, &owned, NULL, NULL, NULL, 1, true );
	bool			  success		 = owned.Num( ) != 0;
	const char *const sourceSounds[] = { "sound/weapons/laser_trap/warning.mp3",
										 "sound/weapons/laser_trap/hum_loop.wav", "sound/weapons/thermal/explode.mp3" };
	const char *const soundPaths[]	 = { "sound/jk2/base_tripmine_arm.wav", "sound/jk2/base_tripmine_hum.wav",
										 "sound/jk2/base_tripmine_explode.wav" };
	uint64_t		  outputBudget	 = 8u * 1024u * 1024u;
	uint64_t		  workBudget	 = bspSettings_t( ).maximumReferences;
	for ( int i = 0; i < 3 && success; ++i ) {
		const idStr		 output = soundPaths[ i ];
		assetReference_t reference;
		success = ResolveIcarusSound( assets, sourceSounds[ i ], reference ) &&
				  ExportResolvedSound( assets, reference, output, 1024u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			owned.Append( output );
		}
	}
	const char *const sourceImages[] = { "gfx/misc/whiteline2.jpg", "gfx/exp/rocket_2.jpg" };
	const char *const imagePaths[] = { "textures/jk2/base_tripmine_beam.jpg", "textures/jk2/base_tripmine_flash.jpg" };
	for ( int i = 0; i < 2 && success; ++i ) {
		const idStr			  output = imagePaths[ i ];
		assetReference_t	  reference;
		idList<byte>		  bytes;
		idList<byte>		  pixels;
		int					  width;
		int					  height;
		imageDecodeSettings_t limits;
		limits.memoryLimit		= 4u * 1024u * 1024u;
		limits.maximumDimension = 512;
		limits.maximumPixels	= 512u * 512u;
		imageDecodeDiagnostic_t diagnostic;
		success = fileSystem->ReadFile( output, NULL ) < 0 && fileSystem->ReadFile( output + ".pending", NULL ) < 0 &&
				  assets.Find( sourceImages[ i ], reference ) && assets.Read( reference, bytes, 64u * 1024u ) &&
				  R_DecodeJpegMemory( bytes.Ptr( ), bytes.Num( ), pixels, width, height, limits, diagnostic ) &&
				  PublishGeneratedFile( output, bytes.Ptr( ), bytes.Num( ) );
		if ( success ) {
			owned.Append( output );
		}
	}
	// The retail tripMine/laser effect uses a broad blue line and a much thinner, lighter core.
	// Its image varies across S, while the native beam uses T for width.
	const char materials[] =
		"jkx/tripmine/base_beam\n{\ntranslucent\nnoShadows\ntwoSided\n{\nblend add\n"
		"map textures/jk2/base_tripmine_beam.jpg\nclamp\nrotate 0.25\nred 0\ngreen 0\nblue 0.12\n}\n"
		"{\nblend add\nmap textures/jk2/base_tripmine_beam.jpg\nzeroclamp\n"
		"rotate 0.25\ncenterScale 1, 10\nred 0.05\ngreen 0.05\nblue 0.15\n}\n}\n"
		"jkx/tripmine/flash\n{\ntranslucent\nnoShadows\ntwoSided\n{\nblend add\n"
		"map textures/jk2/base_tripmine_flash.jpg\nclamp\nvertexColor\n}\n}\n";
	const char effect[] = "effect effects/jk2/base_tripmine\n{\n"
						  "spawner \"flash\"\n{\ncount 1,1\nsprite\n{\nduration 0.3,0.3\nblend add\n"
						  "material \"jkx/tripmine/flash\"\nstart { size { point 42,42 } fade { point 1 } }\n"
						  "motion { size { envelope linear } fade { envelope linear } }\n"
						  "end { size { point 80,80 } fade { point 0 } }\n}\n}\n"
						  "sound \"explosion\"\n{\nsoundShader \"sound/jk2/base_tripmine_explode\"\n}\n}\n";
	const char definitions[] =
		"entityDef base_tripmine\n{\n\"inherit\" \"tripmine\"\n"
		"\"model\" \"models/jk2/base_tripmine.lwo\"\n"
		"\"beamShader\" \"jkx/tripmine/base_beam\"\n\"fx_explode\" \"effects/jk2/base_tripmine\"\n"
		"\"snd_arm\" \"sound/jk2/base_tripmine_arm\"\n"
		"\"snd_hum\" \"sound/jk2/base_tripmine_hum\"\n}\n";
	const idStr		  files[]	 = { "materials/jk2/base_tripmine.mtr", "effects/jk2/base_tripmine.fx", descriptor };
	const char *const contents[] = { materials, effect, definitions };
	for ( int i = 0; i < 3 && success; ++i ) {
		const idStr &output = files[ i ];
		success = fileSystem->ReadFile( output, NULL ) < 0 && fileSystem->ReadFile( output + ".pending", NULL ) < 0 &&
				  PublishGeneratedFile( output, contents[ i ], int( strlen( contents[ i ] ) ) );
		if ( success ) {
			owned.Append( output );
		}
	}
	if ( success ) {
		common->Printf( "jkxQ3Convert: exported JK2 Base tripmine model and authored cues (native beam and flash "
						"approximation)\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 Base tripmine export failed; incomplete owned outputs removed" );
}

static void ExportJK2BaseSecurity( const char *base ) {
	const idStr output = "def/base_security.def";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 Base security bundle already exists" );
		return;
	}
	if ( fileSystem->ReadFile( "def/shuttle_guards.def", NULL ) <= 0 ||
		 fileSystem->ReadFile( "models/jk2/e11_world.md5mesh", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-shuttle-guards before jk2-base-security to stage the shared E-11" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}

	const char			*mesh		 = "models/players/imperial/model.glm";
	const char			*skin		 = "models/players/imperial/model_officer.skin";
	const char			*skeleton	 = "models/players/_humanoid/_humanoid.gla";
	const char			*officerStem = "base_security_officer";
	idList<idStr>		 owned;
	skeletalAttachment_t rifle = { "*r_hand", idStr( ), vec3_origin, ang_zero };
	ExportSkeletal( base, mesh, skeleton, officerStem, NULL, NULL, skin, 0.0f, true, &owned, &rifle, NULL, NULL, 1,
					false, NULL, true );
	bool			  success	   = owned.Num( ) != 0;
	idStr			  definitions  = "model base_security_officer_model\n{\n"
									 "mesh models/jk2/base_security_officer.md5mesh\n"
									 "offset ( 0 0 24 )\n"
									 "channel torso ( *lower_lumbar *Motion )\nchannel legs ( *origin -*lower_lumbar -*Motion )\n";
	const char *const clips[]	   = { "BOTH_STAND3",		  "BOTH_WALK1",			 "BOTH_RUN1",	 "BOTH_PAIN1",
									   "BOTH_DEATH1",		  "BOTH_DEATH2",		 "BOTH_DEATH3",	 "BOTH_ATTACK3",
									   "BOTH_CROUCH1IDLE",	  "BOTH_CROUCH1WALK",	 "BOTH_BUTTON2", "BOTH_CONSOLE1",
									   "BOTH_DEATH_CROUCHED", "BOTH_FALLDEATH1INAIR" };
	const char *const aliases[]	   = { "idle",
									   "walk",
									   "run",
									   "pain",
									   "death1",
									   "death2",
									   "death3",
									   "ranged_attack",
									   "crouch_idle",
									   "crouch_walk",
									   "BOTH_BUTTON2",
									   "BOTH_CONSOLE1",
									   "death_crouched",
									   "BOTH_FALLDEATH1INAIR" };
	const float		  rootSpeeds[] = { 0.0f, 55.0f, 200.0f, 0.0f, 0.0f, 0.0f, 0.0f,
									   0.0f, 0.0f,	40.0f,	0.0f, 0.0f, 0.0f, 0.0f };
	for ( int i = 0; i < int( sizeof( clips ) / sizeof( clips[ 0 ] ) ) && success; ++i ) {
		const idStr clipStem = idStr( officerStem ) + "_" + aliases[ i ];
		const int	before	 = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, clipStem, NULL, clips[ i ], NULL, rootSpeeds[ i ], false, &owned, NULL,
						NULL, NULL, 1, false, NULL, true );
		success = owned.Num( ) > before;
		if ( i != 1 && i != 2 ) {
			definitions += va( "anim %s models/jk2/%s.md5anim\n", aliases[ i ], clipStem.c_str( ) );
		}
		if ( idStr::Icmp( aliases[ i ], "ranged_attack" ) == 0 ) {
			definitions += "{\nframe 2 ai_attack weapon rhand\n}\n";
		}
	}
	success = success && AppendJK2WalkRunFootsteps( base, "imperial", "boot", "base_security_officer_walk",
													"base_security_officer_run", definitions );
	const char *const sourceModels[] = { "models/map_objects/kejim/sec_panel.md3", "models/items/key.md3" };
	const char *const modelStems[]	 = { "base_security_panel", "base_security_key" };
	for ( int i = 0; i < 2 && success; ++i ) {
		success = ExportStaticMd3( base, sourceModels[ i ], modelStems[ i ], &owned );
	}
	const char *const sourceSounds[] = { "sound/movers/sec_panel_fail.mp3", "sound/movers/sec_panel_pass.mp3",
										 "sound/weapons/key_pkup.mp3" };
	const char *const sounds[]		 = { "sound/jk2/base_security_fail.wav", "sound/jk2/base_security_pass.wav",
										 "sound/jk2/base_security_pickup.wav" };
	uint64_t		  outputBudget	 = 8u * 1024u * 1024u;
	uint64_t		  workBudget	 = bspSettings_t( ).maximumReferences;
	for ( int i = 0; i < 3 && success; ++i ) {
		assetReference_t reference;
		const idStr		 sound = sounds[ i ];
		success = ResolveIcarusSound( assets, sourceSounds[ i ], reference ) &&
				  ExportResolvedSound( assets, reference, sound, 1024u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			owned.Append( sound );
		}
	}
	definitions += "}\nentityDef base_security_officer\n{\n\"inherit\" \"humanoid_death\"\n"
				   "\"spawnclass\" \"idAI\"\n\"voice_profile\" \"imperial\"\n"
				   "\"snd_footstep\" \"footstep_boot\"\n"
				   "\"model\" \"base_security_officer_model\"\n\"health\" \"40\"\n\"team\" \"1\"\n"
				   "\"use_aas\" \"aas32\"\n\"mins\" \"-16 -16 0\"\n\"maxs\" \"16 16 64\"\n"
				   "\"action_rangedAttack\" \"1\"\n\"action_rangedAttack_anim\" \"ranged_attack\"\n"
				   "\"action_rangedAttack_rate\" \"0.8\"\n\"action_rangedAttack_overrideLegs\" \"0\"\n"
				   "\"def_attack_e11\" \"projectile_e11_guard\"\n\"attack_e11_accuracy\" \"6\"\n"
				   "\"painThreshold\" \"1\"\n\"def_attach_e11\" \"base_security_officer_e11\"\n"
				   "\"crouch_weapon_spine\" \"1\"\n"
				   "}\n"
				   "entityDef base_security_officer_e11\n{\n\"inherit\" \"e11_held\"\n";
	definitions +=
		va( "\"joint\" \"%s\"\n\"joint_local_offset\" \"%.9g %.9g %.9g\"\n"
			"\"angles\" \"%.9g %.9g %.9g\"\n}\n",
			rifle.joint.c_str( ), double( rifle.offset.x ), double( rifle.offset.y ), double( rifle.offset.z ),
			double( rifle.angles.pitch ), double( rifle.angles.yaw ), double( rifle.angles.roll ) );
	definitions += "entityDef base_security_panel\n{\n\"spawnclass\" \"idStaticEntity\"\n"
				   "\"model\" \"models/jk2/base_security_panel.lwo\"\n\"solid\" \"1\"\n\"usable\" \"1\"\n"
				   "\"mins\" \"-8 -8 -8\"\n\"maxs\" \"8 8 8\"\n"
				   "\"security_inventory_name\" \"#str_981108\"\n"
				   "\"snd_fail\" \"sound/jk2/base_security_fail\"\n"
				   "\"snd_pass\" \"sound/jk2/base_security_pass\"\n}\n"
				   "entityDef base_security_key\n{\n\"spawnclass\" \"idItem\"\n"
				   "\"model\" \"models/jk2/base_security_key.lwo\"\n"
				   "\"mins\" \"-4 -4 0\"\n\"maxs\" \"4 4 4\"\n"
				   "\"inv_name\" \"#str_981108\"\n\"inv_carry\" \"1\"\n\"respawn\" \"0\"\n"
				   "\"triggerbounds\" \"16 16 16\"\n"
				   "\"snd_acquire\" \"sound/jk2/base_security_pickup\"\n}\n";
	for ( int key = 2; key <= 4; ++key ) {
		definitions += va( "entityDef base_security_key%d\n{\n\"inherit\" \"base_security_key\"\n"
						   "\"inv_name\" \"#str_%d\"\n}\n",
						   key, 981107 + key );
	}
	if ( success && PublishGeneratedFile( output, definitions.c_str( ), definitions.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 Base security officer, panel and key bundle\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 Base security bundle failed; incomplete owned outputs removed" );
}

static void ExportJK2DefaultImperial( const char *base ) {
	const idStr		  descriptor  = "def/default_imperial.def";
	const idStr		  soundDecl	  = "sound/default_imperial.sndshd";
	const idStr		  soundOutput = "sound/jk2/bryar_primary.wav";
	const char *const officerDef  = "def/base_security.def";
	if ( fileSystem->ReadFile( officerDef, NULL ) <= 0 || !DeclManager_RegisterFile( officerDef, DECL_ENTITYDEF ) ) {
		common->Warning( "jkxQ3Convert: export Base security before the default Imperial officer" );
		return;
	}
	if ( fileSystem->ReadFile( descriptor, NULL ) >= 0 || fileSystem->ReadFile( descriptor + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( soundDecl, NULL ) >= 0 || fileSystem->ReadFile( soundDecl + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( soundOutput, NULL ) >= 0 ||
		 fileSystem->ReadFile( soundOutput + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: default Imperial bundle outputs already exist" );
		return;
	}

	// Preserve the gray uniform and omit the security officer's key mesh.
	const char			*mesh	  = "models/players/imperial/model.glm";
	const char			*skeleton = "models/players/_humanoid/_humanoid.gla";
	idList<idStr>		 owned;
	skeletalAttachment_t hand = { "*r_hand", idStr( ), vec3_origin, ang_zero };
	ExportSkeletal( base, mesh, skeleton, "default_imperial", NULL, NULL, "models/players/imperial/model_default.skin",
					0.0f, true, &owned, &hand, "l_arm_key", NULL, 1, false, NULL, true );
	idVec3 pistolMuzzle = vec3_origin;
	bool success = owned.Num( ) != 0 && hand.joint.Length( ) != 0;
	if ( success ) {
		const int count = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, "default_imperial_attack", NULL, "BOTH_ATTACK2", NULL, 0.0f, false,
						&owned, NULL, NULL, NULL, 1, false, NULL, true );
		success = owned.Num( ) > count;
	}
	if ( success ) {
		const int count = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, "default_imperial_idle", NULL, "TORSO_WEAPONIDLE2", NULL, 0.0f, false,
						&owned, NULL, NULL, NULL, 1, false, NULL, true );
		success = owned.Num( ) > count;
	}
	if ( success ) {
		const int count = owned.Num( );
		ExportSkeletal( base, "models/weapons2/briar_pistol/briar_pistol_w.glm", "*default", "bryar_world", NULL, NULL,
						"-", 0.0f, false, &owned );
		success = owned.Num( ) > count;
	}
	if ( success ) {
		// Raven equips NPC_Imperial with WP_BLASTER_PISTOL, which uses a separate world model.
		const int count = owned.Num( );
		ExportSkeletal( base, "models/weapons2/imp_pistol/pistol_w.glm", "*default", "imperial_pistol_world", NULL,
						NULL, "-", 0.0f, false, &owned, NULL, NULL, NULL, 1, false, &pistolMuzzle );
		success = owned.Num( ) > count;
	}
	if ( success ) {
		assetSet_t		 assets;
		assetReference_t reference;
		uint64_t		 outputBudget = 1024u * 1024u;
		uint64_t		 workBudget	  = bspSettings_t( ).maximumReferences;
		success = OpenSources( base, assets ) &&
				  ResolveIcarusSound( assets, "sound/weapons/bryar/fire.mp3", reference ) &&
				  ExportResolvedSound( assets, reference, soundOutput, 1024u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			owned.Append( soundOutput );
		}
	}
	if ( success ) {
		const char sound[] = "bryar_primary\n{\nsound/jk2/bryar_primary.wav\n}\n";
		success			   = PublishGeneratedFile( soundDecl, sound, sizeof( sound ) - 1 );
		if ( success ) {
			owned.Append( soundDecl );
		}
	}
	if ( success ) {
		idStr definition = "model default_imperial_model\n{\ninherit base_security_officer_model\n"
						   "mesh models/jk2/default_imperial.md5mesh\n";
		AppendJK2ActorChannels( definition );
		definition += "anim idle models/jk2/default_imperial_idle.md5anim\n"
					  "anim ranged_attack models/jk2/default_imperial_attack.md5anim\n"
					  "{\nframe 2 ai_attack weapon rhand\n}\n}\n"
					  "entityDef default_imperial\n{\n\"inherit\" \"humanoid_death\"\n"
					  "\"spawnclass\" \"idAI\"\n\"voice_profile\" \"imperial\"\n"
					  "\"snd_footstep\" \"footstep_boot\"\n"
					  "\"model\" \"default_imperial_model\"\n\"health\" \"20\"\n\"team\" \"1\"\n"
					  "\"use_aas\" \"aas32\"\n\"mins\" \"-16 -16 0\"\n\"maxs\" \"16 16 64\"\n"
					  "\"action_rangedAttack\" \"1\"\n\"action_rangedAttack_anim\" \"ranged_attack\"\n"
					  "\"action_rangedAttack_rate\" \"0.4\"\n\"action_rangedAttack_overrideLegs\" \"0\"\n"
					  "\"def_attack_bryar\" \"bryar_imperial_projectile\"\n\"attack_bryar_accuracy\" \"0.75\"\n"
					  "\"painThreshold\" \"1\"\n\"def_attach_bryar\" \"imperial_pistol_held\"\n"
					  "}\n"
					  "model bryar_world_model\n{\nmesh models/jk2/bryar_world.md5mesh\n}\n"
					  "model imperial_pistol_world_model\n{\nmesh models/jk2/imperial_pistol_world.md5mesh\n}\n"
					  "entityDef imperial_pistol_held\n{\n\"spawnclass\" \"idAnimatedEntity\"\n"
					  "\"model\" \"imperial_pistol_world_model\"\n"
					  "\"noclipmodel\" \"1\"\n\"remove\" \"1\"\n\"weapon_attachment\" \"1\"\n";
		definition +=
			va( "\"joint\" \"%s\"\n\"joint_local_offset\" \"%.9g %.9g %.9g\"\n\"angles\" \"%.9g %.9g %.9g\"\n"
				"\"muzzle_attack\" \"bryar\"\n\"muzzle_offset\" \"%.9g %.9g %.9g\"\n}\n",
				hand.joint.c_str( ), double( hand.offset.x ), double( hand.offset.y ), double( hand.offset.z ),
				double( hand.angles.pitch ), double( hand.angles.yaw ), double( hand.angles.roll ),
				double( pistolMuzzle.x ), double( pistolMuzzle.y ), double( pistolMuzzle.z ) );
		definition +=
			"entityDef bryar_imperial_projectile\n{\n\"inherit\" \"bryar_player_projectile\"\n"
			"\"snd_attack\" \"bryar_primary\"\n"
			"\"def_damage\" \"damage_bryar_imperial\"\n\"velocity\" \"1800 0 0\"\n\"fuse\" \"10\"\n\"snd_fly\" "
			"\"\"\n\"snd_tracer\" \"\"\n"
			"\"shield_reflectable\" \"1\"\n\"death_only_player_impulse\" \"1\"\n"
			"\"mins\" \"-1 -1 -1\"\n\"maxs\" \"1 1 1\"\n\"impact_gib\" \"0\"\n\"push\" \"300\"\n}\n"
			"entityDef damage_bryar_imperial\n{\n\"inherit\" \"damage_blaster\"\n"
			"\"damage\" \"14\"\n\"knockback\" \"0\"\n\"noDifficultyScale\" \"1\"\n\"noDynamicProtection\" \"1\"\n}\n";
		success = success && PublishGeneratedFile( descriptor, definition.c_str( ), definition.Length( ) );
		if ( success ) {
			owned.Append( descriptor );
			success = DeclManager_RegisterFile( soundDecl, DECL_SOUND ) &&
					  DeclManager_RegisterFile( descriptor, DECL_ENTITYDEF );
		}
	}
	if ( success ) {
		common->Printf( "jkxQ3Convert: exported default JK2 Imperial and Bryar pistol assets\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: default JK2 Imperial export failed; incomplete owned outputs removed" );
}

static void ExportJK2PostBooth( ) {
	const idStr output = "def/post_booth.def";
	if ( fileSystem->ReadFile( "def/base_security.def", NULL ) <= 0 ||
		 fileSystem->ReadFile( "models/jk2/base_security_officer.md5mesh", NULL ) <= 0 ||
		 fileSystem->ReadFile( "models/jk2/base_security_key.lwo", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-base-security before the Post booth bundle" );
		return;
	}
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 Post booth declaration already exists" );
		return;
	}
	const char definition[] = "entityDef post_booth_officer\n{\n"
							  "\"inherit\" \"base_security_officer\"\n\"def_security_key\" \"post_goodie_key\"\n}\n"
							  "entityDef post_goodie_key\n{\n\"inherit\" \"base_security_key\"\n"
							  "\"inv_name\" \"#str_981114\"\n\"mins\" \"-8 -8 0\"\n\"maxs\" \"8 8 16\"\n}\n";
	if ( !PublishGeneratedFile( output, definition, sizeof( definition ) - 1 ) ) {
		common->Warning( "jkxQ3Convert: cannot publish the JK2 Post booth declaration" );
		return;
	}
	if ( !DeclManager_RegisterFile( "def/base_security.def", DECL_ENTITYDEF ) ||
		 !DeclManager_RegisterFile( output, DECL_ENTITYDEF ) ) {
		fileSystem->RemoveFileChecked( output );
		common->Warning( "jkxQ3Convert: cannot register the JK2 Post booth declaration" );
		return;
	}
	common->Printf( "jkxQ3Convert: exported the JK2 Post booth officer and goodie key\n" );
}

static void ExportJK2Reticles( const char *base ) {
	const char				*definition = "def/crosshairs.def";
	const char				*materials	= "materials/jk2/crosshairs.mtr";
	const bspSettings_t		 limits;
	idStr					 paths[ 10 ];
	for ( int i = 0; i < 10; ++i ) {
		paths[ i ] = va( "textures/jk2/crosshairs/crosshair%c.tga", 'a' + i );
		if ( fileSystem->ReadFile( paths[ i ], NULL ) >= 0 ||
			 fileSystem->ReadFile( paths[ i ] + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: JK2 reticle output already exists: %s", paths[ i ].c_str( ) );
			return;
		}
	}
	if ( fileSystem->ReadFile( materials, NULL ) >= 0 || fileSystem->ReadFile( definition, NULL ) >= 0 ||
		 fileSystem->ReadFile( "def/crosshairs.def.pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 reticle declaration already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets, limits ) ) {
		return;
	}
	idList<idStr> written;
	idFile_Memory decl;
	idFile_Memory shaders;
	decl.Printf( "entityDef jk2_crosshairs {\n" );
	bool complete = true;
	for ( int i = 0; i < 10; ++i ) {
		const idStr		 member = va( "gfx/2d/crosshair%c.tga", 'a' + i );
		assetReference_t reference;
		if ( !assets.Find( member, reference ) ) {
			if ( i == 9 ) {
				common->Printf( "jkxQ3Convert: optional retail JK2 reticle j absent\n" );
			} else {
				common->Warning( "jkxQ3Convert: missing required retail JK2 reticle '%s'", member.c_str( ) );
				complete = false;
			}
			break;
		}
		idList<unsigned char> encoded;
		imageDecodeSettings_t decode;
		decode.maximumDimension = 512;
		decode.maximumPixels	= 512 * 512;
		decode.memoryLimit		= 6u * 1024u * 1024u;
		decode.cancelled		= limits.cancelled;
		decode.context			= limits.context;
		imageDecodeDiagnostic_t diagnostic;
		idList<byte>			pixels;
		int						width  = 0;
		int						height = 0;
		if ( !assets.Read( reference, encoded, 4u * 1024u * 1024u ) ||
			 !R_DecodeTgaMemory( encoded.Ptr( ), encoded.Num( ), pixels, width, height, decode, diagnostic ) ||
			 !PublishGeneratedFile( paths[ i ], encoded.Ptr( ), encoded.Num( ) ) ) {
			common->Warning( "jkxQ3Convert: failed retail JK2 reticle '%s'", member.c_str( ) );
			complete = false;
			break;
		}
		written.Append( paths[ i ] );
		const idStr material = va( "jk2/crosshairs/crosshair%c", 'a' + i );
		shaders.Printf(
			"%s\n{\n sort gui\n {\n blend blend\n colored\n linear\n clamp\n forceHighQuality\n map %s\n }\n}\n",
			material.c_str( ), paths[ i ].c_str( ) );
		decl.Printf( "\"crosshair_%d\" \"%s\"\n", i, material.c_str( ) );
	}
	decl.Printf( "}\n" );
	if ( complete ) {
		complete = PublishGeneratedFile( materials, shaders.GetDataPtr( ), shaders.Length( ) );
		if ( complete ) {
			written.Append( materials );
		}
	}
	if ( complete && PublishGeneratedFile( definition, decl.GetDataPtr( ), decl.Length( ) ) ) {
		written.Append( definition );
		if ( DeclManager_RegisterFile( definition, DECL_ENTITYDEF ) ) {
			common->Printf( "jkxQ3Convert: exported native JK2 reticles\n" );
			return;
		}
	}
	for ( int i = written.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( written[ i ] );
	}
	common->Warning( "jkxQ3Convert: could not publish JK2 reticle bundle" );
}

static void ExportJK2Bacta( const char *base ) {
	const idStr output = "def/bacta.def";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 bacta bundle already exists" );
		return;
	}
	idList<idStr> owned;
	assetSet_t	  assets;
	bool success = ExportStaticMd3( base, "models/items/bacta.md3", "bacta", &owned ) && OpenSources( base, assets );
	uint64_t outputBudget = 8u * 1024u * 1024u;
	uint64_t workBudget	  = bspSettings_t( ).maximumReferences;
	for ( int i = 0; success && i <= 4; ++i ) {
		const idStr member = i == 0 ? "sound/weapons/w_pkup.wav" : va( "sound/weapons/force/heal%d.mp3", i );
		const idStr		 path	= i == 0 ? "sound/jk2/bacta_pickup.wav" : va( "sound/jk2/bacta_heal%d.wav", i );
		assetReference_t source;
		success = ResolveIcarusSound( assets, member, source ) &&
				  ExportResolvedSound( assets, source, path, 1024u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			owned.Append( path );
		}
	}
	static const char text[] =
		"entityDef bacta\n{\n\"spawnclass\" \"idItem\"\n\"model\" \"models/jk2/bacta.lwo\"\n"
		"\"inv_carry\" \"1\"\n\"inv_name\" \"#str_981113\"\n\"inv_bacta\" \"1\"\n"
		"\"mins\" \"-8 -8 0\"\n\"maxs\" \"8 8 16\"\n\"respawn\" \"0\"\n\"triggerbounds\" \"16 16 16\"\n"
		"\"snd_acquire\" \"sound/jk2/bacta_pickup\"\n}\n";
	if ( success && PublishGeneratedFile( output, text, sizeof( text ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 bacta model and cues\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 bacta bundle failed" );
}

static void ExportJK2FloorStations( const char *base ) {
	const idStr definition		 = "def/floor_stations.def";
	const idStr soundDeclaration = "sound/floor_stations.sndshd";
	if ( fileSystem->ReadFile( definition, NULL ) >= 0 || fileSystem->ReadFile( definition + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( soundDeclaration, NULL ) >= 0 ||
		 fileSystem->ReadFile( soundDeclaration + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 floor-station bundle already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	const char *const models[] = { "models/items/a_shield_converter.md3", "models/items/a_pwr_converter.md3" };
	const char *const names[]  = { "floor_station_shield", "floor_station_ammo" };
	const char *const cues[]   = { "run", "done", "empty" };
	const char *const sourceSounds[ 2 ][ 3 ] = {
		{ "sound/interface/shieldcon_run.wav", "sound/interface/shieldcon_done.mp3",
		  "sound/interface/shieldcon_empty.mp3" },
		{ "sound/interface/ammocon_run.wav", "sound/interface/ammocon_done.mp3",
		  "sound/interface/ammocon_empty.mp3" } };
	idList<idStr> owned;
	idStr		  defs;
	idStr		  sounds;
	uint64_t	  outputBudget = 8u * 1024u * 1024u;
	uint64_t	  workBudget   = bspSettings_t( ).maximumReferences;
	bool		  success	   = true;
	for ( int station = 0; success && station < 2; ++station ) {
		defs += va( "entityDef %s\n{\n\"inherit\" \"floor_station\"\n\"noclipmodel\" \"1\"\n"
					"\"model\" \"models/jk2/%s.lwo\"\n",
					names[ station ], names[ station ] );
		for ( int cue = 0; success && cue < 3; ++cue ) {
			const idStr		 cueName = idStr( names[ station ] ) + "_" + cues[ cue ];
			const idStr		 sample	 = idStr( "sound/jk2/" ) + cueName + ".wav";
			assetReference_t reference;
			success = assets.Find( sourceSounds[ station ][ cue ], reference ) &&
					  ExportResolvedSound( assets, reference, sample, 1024u * 1024u, &outputBudget, &workBudget );
			if ( !success ) {
				common->Warning( "jkxQ3Convert: missing or invalid floor-station cue '%s'",
								 sourceSounds[ station ][ cue ] );
				break;
			}
			owned.Append( sample );
			sounds +=
				va( "%s\n{\n%s%s\n}\n", cueName.c_str( ), cue == 0 ? "looping\nnoRandomStart\n" : "", sample.c_str( ) );
			defs += va( "\"snd_station_%s\" \"%s\"\n", cues[ cue ], cueName.c_str( ) );
		}
		defs += "}\n";
	}
	assets.Close( );
	// Use the ordinary native animation writer so parm8/parm9 select the empty frame.
	for ( int station = 0; success && station < 2; ++station ) {
		success = ExportStaticMd3( base, models[ station ], names[ station ], &owned );
	}
	if ( success && PublishGeneratedFile( soundDeclaration, sounds.c_str( ), sounds.Length( ) ) ) {
		owned.Append( soundDeclaration );
		if ( PublishGeneratedFile( definition, defs.c_str( ), defs.Length( ) ) ) {
			common->Printf( "jkxQ3Convert: exported both native JK2 floor-station models and six authored cues\n" );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 floor-station bundle failed; incomplete owned outputs removed" );
}

static void ExportJK2ShieldPickups( const char *base ) {
	const idStr definition = "def/shield_pickups.def";
	const idStr sound	   = "sound/jk2/shield_pickup.wav";
	if ( fileSystem->ReadFile( definition, NULL ) >= 0 || fileSystem->ReadFile( definition + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 shield pickup bundle already exists" );
		return;
	}
	idList<idStr>	 owned;
	bool			 success = ExportStaticMd3( base, "models/items/psd_sm.md3", "shield_small", &owned ) &&
							   ExportStaticMd3( base, "models/items/psd.md3", "shield_large", &owned );
	assetSet_t		 assets;
	assetReference_t source;
	uint64_t		 outputBudget = 1024u * 1024u;
	uint64_t		 workBudget	  = bspSettings_t( ).maximumReferences;
	if ( success && OpenSources( base, assets ) &&
		 ResolveIcarusSound( assets, "sound/player/pickupshield.mp3", source ) &&
		 ExportResolvedSound( assets, source, sound, 1024u * 1024u, &outputBudget, &workBudget ) ) {
		owned.Append( sound );
	} else {
		success = false;
	}
	static const char text[] =
		"entityDef shield_small\n{\n\"spawnclass\" \"idItem\"\n\"model\" "
		"\"models/jk2/shield_small.lwo\"\n"
		"\"inv_armor\" \"25\"\n\"inv_name\" \"#str_981112\"\n\"respawn\" \"0\"\n\"triggerbounds\" \"16 16 16\"\n"
		"\"mins\" \"-8 -8 -4\"\n\"maxs\" \"8 8 16\"\n"
		"\"snd_acquire\" \"sound/jk2/shield_pickup\"\n}\n"
		"entityDef shield_large\n{\n\"inherit\" \"shield_small\"\n"
		"\"model\" \"models/jk2/shield_large.lwo\"\n\"inv_armor\" \"50\"\n}\n";
	if ( success && PublishGeneratedFile( definition, text, sizeof( text ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 shield pickups and acquisition cue\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 shield pickup bundle failed" );
}

static void ExportJK2RackItems( const char *base ) {
	const idStr definition = "def/rack_items.def";
	const idStr sound	   = "sound/jk2/rack_pickup.wav";
	if ( fileSystem->ReadFile( definition, NULL ) >= 0 || fileSystem->ReadFile( definition + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 rack item bundle already exists" );
		return;
	}
	idList<idStr>	 owned;
	assetSet_t		 assets;
	assetReference_t source;
	uint64_t		 outputBudget = 1024u * 1024u;
	uint64_t		 workBudget	  = bspSettings_t( ).maximumReferences;
	bool			 success	  = ExportStaticMd3( base, "models/items/energy_cell.md3", "rack_energy", &owned ) &&
									ExportStaticMd3( base, "models/items/medpac.md3", "rack_medpac", &owned );
	if ( success && OpenSources( base, assets ) && ResolveIcarusSound( assets, "sound/weapons/w_pkup.wav", source ) &&
		 ExportResolvedSound( assets, source, sound, 1024u * 1024u, &outputBudget, &workBudget ) ) {
		owned.Append( sound );
	} else {
		success = false;
	}
	// The stock items.dat rows specify 25 energy and 20 health. GunRackAddItem adds 10 energy on hard.
	static const char text[] =
		"entityDef rack_energy\n{\n\"spawnclass\" \"idItem\"\n\"model\" \"models/jk2/rack_energy.lwo\"\n"
		"\"inv_ammo_blaster\" \"25\"\n\"inv_name\" \"#str_981150\"\n\"triggerbounds\" \"16 16 16\"\n"
		"\"snd_acquire\" \"sound/jk2/rack_pickup\"\n}\n"
		"entityDef rack_energy_hard\n{\n\"inherit\" \"rack_energy\"\n\"inv_ammo_blaster\" \"35\"\n}\n"
		"entityDef rack_medpac\n{\n\"spawnclass\" \"idItem\"\n\"model\" \"models/jk2/rack_medpac.lwo\"\n"
		"\"inv_health\" \"20\"\n\"inv_name\" \"#str_981151\"\n\"triggerbounds\" \"16 16 16\"\n"
		"\"snd_acquire\" \"sound/jk2/rack_pickup\"\n}\n"
		"entityDef rack_e11\n{\n\"inherit\" \"item_e11\"\n\"spawnclass\" \"idItem\"\n}\n";
	if ( success && PublishGeneratedFile( definition, text, sizeof( text ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 rack item bundle\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 rack item bundle failed" );
}

static void ExportJK2Cargo( const char *base ) {
	const idStr		  definition = "def/cargo.def";
	const idStr		  outputs[]	 = { "sound/jk2/cargo_explode.wav", "sound/jk2/battery_pickup.wav" };
	const char *const sources[] = { "sound/weapons/explosions/cargoexplode.wav", "sound/interface/pickup_battery.mp3" };
	if ( fileSystem->ReadFile( definition, NULL ) >= 0 || fileSystem->ReadFile( definition + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 cargo bundle already exists" );
		return;
	}
	idList<idStr> owned;
	assetSet_t	  assets;
	uint64_t	  outputBudget = 2u * 1024u * 1024u;
	uint64_t	  workBudget   = bspSettings_t( ).maximumReferences;
	bool		  success =
		ExportStaticMd3( base, "models/items/battery.md3", "cargo_battery", &owned ) && OpenSources( base, assets );
	for ( int i = 0; success && i < 2; ++i ) {
		assetReference_t source;
		success = ResolveIcarusSound( assets, sources[ i ], source ) &&
				  ExportResolvedSound( assets, source, outputs[ i ], 1024u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			owned.Append( outputs[ i ] );
		}
	}
	static const char text[] =
		"entityDef cargo\n{\n\"inherit\" \"breakable\"\n\"breakable\" \"1\"\n\"health\" \"25\"\n"
		"\"damage_filter\" \"heavy\"\n\"breakable_splash\" \"damage_cargo\"\n"
		"\"snd_break\" \"sound/jk2/cargo_explode\"\n"
		"\"fx_break\" \"effects/explosions/surface/medium.fx\"\n}\n"
		"entityDef damage_cargo\n{\n\"damage\" \"1\"\n\"radius\" \"96\"\n"
		"\"noDifficultyScale\" \"1\"\n\"noDynamicProtection\" \"1\"\n}\n"
		"entityDef cargo_battery\n{\n\"spawnclass\" \"idItem\"\n\"model\" "
		"\"models/jk2/cargo_battery.lwo\"\n"
		"\"inv_name\" \"#str_981152\"\n\"triggerbounds\" \"16 16 16\"\n\"battery_pickup\" \"1000\"\n"
		"\"snd_acquire\" \"sound/jk2/battery_pickup\"\n}\n";
	if ( success && PublishGeneratedFile( definition, text, sizeof( text ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 cargo effects and battery pickup\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 cargo bundle failed" );
}

struct scoreExit_t {
	idStr		cue;
	idStr		marker;
	idList<int> times;
};

struct scoreTrack_t {
	idDict				entries;
	idList<scoreExit_t> exits;
};

static bool ScoreIdentifier( const idToken &token, idStr &name ) {
	name = token;
	name.ToLower( );
	if ( name.IsEmpty( ) || name.Length( ) > 63 ) {
		return false;
	}
	for ( int i = 0; i < name.Length( ); ++i ) {
		const char ch = name[ i ];
		if ( !( ch >= 'a' && ch <= 'z' ) && !( ch >= '0' && ch <= '9' ) && ch != '_' ) {
			return false;
		}
	}
	return true;
}

static bool ReadScoreGroup( idLexer &lexer, const char *name ) {
	idToken key;
	idToken value;
	while ( lexer.ReadToken( &key ) && key != "}" && lexer.ReadToken( &value ) && value != "}" ) {
		if ( value != "{" ) {
			continue;
		}
		if ( key.Icmp( name ) == 0 ) {
			return true;
		}
		if ( !lexer.SkipBracedSection( false ) ) {
			return false;
		}
	}
	return false;
}

static bool OpenScoreMetadata( idLexer &lexer, const idList<unsigned char> &bytes ) {
	lexer.SetFlags( LEXFL_NOERRORS | LEXFL_NOWARNINGS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS );
	return lexer.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, "ext_data/dms.dat" ) !=
		   0;
}

static bool ScoreMilliseconds( idToken &value, int &time ) {
	if ( value.type != TT_NUMBER ) {
		return false;
	}
	const double seconds = value.GetDoubleValue( );
	if ( !( seconds >= 0 && seconds <= 600 ) ) {
		return false;
	}
	time = int( seconds * 1000.0 + 0.5 );
	return true;
}

static bool ReadScoreTimes( idLexer &lexer, idDict &times, scoreExit_t *exit ) {
	idToken key;
	idToken value;
	while ( lexer.ReadToken( &key ) ) {
		if ( key == "}" ) {
			return !lexer.HadError( );
		}
		if ( !lexer.ReadToken( &value ) ) {
			return false;
		}
		if ( exit != NULL && key.Icmp( "nextfile" ) == 0 ) {
			if ( !exit->cue.IsEmpty( ) || !ScoreIdentifier( value, exit->cue ) ) {
				return false;
			}
		} else if ( exit != NULL && key.Icmp( "nextmark" ) == 0 ) {
			if ( !exit->marker.IsEmpty( ) || !ScoreIdentifier( value, exit->marker ) ) {
				return false;
			}
		} else {
			const char *prefix		 = exit != NULL ? "time" : "marker";
			const int	prefixLength = int( strlen( prefix ) );
			idStr		name;
			int			milliseconds;
			if ( !ScoreIdentifier( key, name ) || name.Icmpn( prefix, prefixLength ) != 0 ||
				 name.Length( ) <= prefixLength || !ScoreMilliseconds( value, milliseconds ) ||
				 times.FindKey( name ) != NULL || times.GetNumKeyVals( ) >= ( exit != NULL ? 128 : 16 ) ) {
				return false;
			}
			for ( int i = prefixLength; i < name.Length( ); ++i ) {
				if ( name[ i ] < '0' || name[ i ] > '9' ) {
					return false;
				}
			}
			times.SetInt( name, milliseconds );
		}
	}
	return false;
}

static bool ReadScoreTrack( const idList<unsigned char> &bytes, const char *name, scoreTrack_t &track ) {
	idLexer lexer;
	if ( !OpenScoreMetadata( lexer, bytes ) || !ReadScoreGroup( lexer, "musicfiles" ) ||
		 !ReadScoreGroup( lexer, name ) ) {
		return false;
	}
	bool	haveEntries = false;
	idToken key;
	while ( lexer.ReadToken( &key ) ) {
		if ( key == "}" ) {
			return !lexer.HadError( ) && track.exits.Num( ) > 0;
		}
		if ( !lexer.ExpectTokenString( "{" ) ) {
			return false;
		}
		if ( key.Icmp( "entry" ) == 0 ) {
			if ( haveEntries || !ReadScoreTimes( lexer, track.entries, NULL ) ) {
				return false;
			}
			haveEntries = true;
		} else if ( key.Icmp( "exit" ) == 0 && track.exits.Num( ) < 4 ) {
			scoreExit_t exit;
			idDict		times;
			if ( !ReadScoreTimes( lexer, times, &exit ) || exit.cue.IsEmpty( ) || times.GetNumKeyVals( ) == 0 ) {
				return false;
			}
			for ( int i = 0; i < times.GetNumKeyVals( ); ++i ) {
				exit.times.Append( times.GetInt( times.GetKeyVal( i )->GetKey( ) ) );
			}
			track.exits.Append( exit );
		} else {
			return false;
		}
	}
	return false;
}

static bool ReadScoreMap( const idList<unsigned char> &bytes, const char *map, idStr ( &tracks )[ 2 ] ) {
	idLexer lexer;
	if ( !OpenScoreMetadata( lexer, bytes ) || !ReadScoreGroup( lexer, "levelmusic" ) ||
		 !ReadScoreGroup( lexer, map ) ) {
		return false;
	}
	idToken key;
	idToken value;
	while ( lexer.ReadToken( &key ) && key != "}" ) {
		const int state = key.Icmp( "explore" ) == 0 ? 0 : key.Icmp( "action" ) == 0 ? 1 : -1;
		if ( state < 0 || !tracks[ state ].IsEmpty( ) || !lexer.ReadToken( &value ) ||
			 !ScoreIdentifier( value, tracks[ state ] ) ) {
			return false;
		}
	}
	return key == "}" && !lexer.HadError( ) && !tracks[ 0 ].IsEmpty( ) && !tracks[ 1 ].IsEmpty( );
}

static bool ExportScoreCue( assetSet_t &assets, const idStr &member, const idStr &cue, bool loop, idDict &durations,
							idStr &declarations, idList<idStr> &owned, uint64_t &outputBudget, uint64_t &workBudget ) {
	if ( durations.FindKey( cue ) != NULL ) {
		return true;
	}
	assetReference_t reference;
	const idStr		 wave = "sound/" + cue + ".wav";
	if ( !assets.Find( member + ".mp3", reference ) ||
		 !ExportResolvedSound( assets, reference, wave, 16u * 1024u * 1024u, &outputBudget, &workBudget ) ) {
		return false;
	}
	owned.Append( wave );
	unsigned char header[ 44 ];
	idFileLocal	  file( fileSystem->OpenFileRead( wave, false ) );
	if ( static_cast<idFile *>( file ) == NULL || file->Read( header, sizeof( header ) ) != int( sizeof( header ) ) ||
		 memcmp( header + 36, "data", 4 ) != 0 || ReadWaveU32( header + 28 ) == 0 ) {
		return false;
	}
	const uint64_t milliseconds = uint64_t( ReadWaveU32( header + 40 ) ) * 1000 / ReadWaveU32( header + 28 );
	if ( milliseconds == 0 || milliseconds > 600000 ) {
		return false;
	}
	durations.SetInt( cue, int( milliseconds ) );
	declarations += va( "%s\n{\nglobal\nno_occlusion\nsoundClass 3\nvolumeDb 0\n%s%s\n}\n", cue.c_str( ),
						loop ? "looping\n" : "", wave.c_str( ) );
	return true;
}

static bool ExportScoreMap( assetSet_t &assets, const idList<unsigned char> &metadata, const char *map,
							const char *death, idDict &durations, idStr &declarations, idStr &defs,
							idList<idStr> &owned, uint64_t &outputBudget, uint64_t &workBudget ) {
	idStr		 tracks[ 2 ];
	scoreTrack_t score[ 2 ];
	if ( !ReadScoreMap( metadata, map, tracks ) || !ReadScoreTrack( metadata, tracks[ 0 ], score[ 0 ] ) ||
		 !ReadScoreTrack( metadata, tracks[ 1 ], score[ 1 ] ) ) {
		common->Warning( "jkxQ3Convert: malformed or unsupported retail score metadata for %s", map );
		return false;
	}
	const idStr		  prefix   = idStr( "jkx/jk2/music/" ) + map + "/";
	const idStr		  source   = idStr( "music/" ) + map + "/";
	const char *const states[] = { "explore", "action" };
	defs +=
		va( "entityDef music_%s\n{\n\"death\" \"%s\"\n\"death_ms\" \"%d\"\n", map, death, durations.GetInt( death ) );
	for ( int state = 0; state < 2; ++state ) {
		const char *label = states[ state ];
		const idStr cue	  = prefix + tracks[ state ];
		if ( !ExportScoreCue( assets, source + tracks[ state ], cue, true, durations, declarations, owned, outputBudget,
							  workBudget ) ) {
			return false;
		}
		const int duration = durations.GetInt( cue );
		defs += va( "\"%s\" \"%s\"\n\"%s_ms\" \"%d\"\n", label, cue.c_str( ), label, duration );
		for ( int i = 0; i < score[ state ].entries.GetNumKeyVals( ); ++i ) {
			const idKeyValue &entry = *score[ state ].entries.GetKeyVal( i );
			const int		  time	= score[ state ].entries.GetInt( entry.GetKey( ) );
			if ( time >= duration ) {
				return false;
			}
			defs += va( "\"%s_entry_%s\" \"%d\"\n", label, entry.GetKey( ).c_str( ), time );
		}
		int count = 0;
		for ( int i = 0; i < score[ state ].exits.Num( ); ++i ) {
			const scoreExit_t &exit		  = score[ state ].exits[ i ];
			const idStr		   transition = prefix + exit.cue;
			if ( ( state == 0 && !exit.marker.IsEmpty( ) ) ||
				 ( !exit.marker.IsEmpty( ) && score[ 0 ].entries.FindKey( exit.marker ) == NULL ) ||
				 !ExportScoreCue( assets, source + exit.cue, transition, false, durations, declarations, owned,
								  outputBudget, workBudget ) ) {
				return false;
			}
			const idStr destination = state == 0 ? idStr( ) : prefix + tracks[ 0 ];
			const int	offset		= exit.marker.IsEmpty( ) ? 0 : score[ 0 ].entries.GetInt( exit.marker );
			for ( int j = 0; j < exit.times.Num( ); ++j ) {
				const int time = exit.times[ j ];
				if ( time >= duration || count >= 512 ) {
					return false;
				}
				defs += va( "\"%s_exit%d\" \"%d\"\n\"%s_cue%d\" \"%s\"\n\"%s_cue_ms%d\" \"%d\"\n"
							"\"%s_entry%d\" \"%s\"\n\"%s_offset%d\" \"%d\"\n",
							label, count, time, label, count, transition.c_str( ), label, count,
							durations.GetInt( transition ), label, count, destination.c_str( ), label, count, offset );
				++count;
			}
		}
		defs += va( "\"%s_exits\" \"%d\"\n", label, count );
	}
	defs += "}\n";
	return true;
}

// Original presentation assets resolved from the player's local Jedi Outcast installation.
static void ExportJK2ForceAudio( const char *base ) {
	struct forceAudio_t {
		const char *power;
		const char *source;
	};

	const forceAudio_t cues[] = {
		{ "jump", "jump.mp3" },			 { "push", "push.mp3" },		   { "pull", "pull.mp3" },
		{ "heal", "heal.wav" },			 { "speed", "speed.mp3" },		   { "grip", "grip.mp3" },
		{ "mindtrick", "distract.wav" }, { "lightning", "lightning.mp3" },
	};
	const idStr definition = "def/force_assets.def";
	const idStr sounds	   = "sound/force.sndshd";
	if ( fileSystem->ReadFile( definition, NULL ) >= 0 || fileSystem->ReadFile( definition + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( sounds, NULL ) >= 0 || fileSystem->ReadFile( sounds + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 Force audio bundle already exists" );
		return;
	}

	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	idStr		  declarations;
	idStr		  defs		   = "entityDef force_assets\n{\n";
	uint64_t	  outputBudget = 8u * 1024u * 1024u;
	uint64_t	  workBudget   = bspSettings_t( ).maximumReferences;
	bool		  complete	   = true;
	for ( const forceAudio_t &cue : cues ) {
		const idStr		 source = idStr( "sound/weapons/force/" ) + cue.source;
		const idStr		 shader = idStr( "jkx/jk2/force/" ) + cue.power;
		const idStr		 output = "sound/" + shader + ".wav";
		assetReference_t reference;
		if ( !assets.Find( source, reference ) ||
			 !ExportResolvedSound( assets, reference, output, 512u * 1024u, &outputBudget, &workBudget ) ) {
			common->Warning( "jkxQ3Convert: unavailable JK2 Force sample '%s'", source.c_str( ) );
			complete = false;
			break;
		}
		owned.Append( output );
		declarations +=
			va( "%s\n{\nminDistance 2\nmaxDistance 24\nvolumeDb 0\n%s\n}\n", shader.c_str( ), output.c_str( ) );
		defs += va( "\"snd_%s\" \"%s\"\n", cue.power, shader.c_str( ) );
	}
	defs += "}\n";
	if ( complete && PublishGeneratedFile( sounds, declarations.c_str( ), declarations.Length( ) ) ) {
		owned.Append( sounds );
		if ( PublishGeneratedFile( definition, defs.c_str( ), defs.Length( ) ) ) {
			common->Printf( "jkxQ3Convert: exported %d JK2 Force cues\n", owned.Num( ) - 1 );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 Force audio export failed; incomplete owned outputs removed" );
}

static void ExportJK2HumanoidAF( const char *base ) {
	const char *const source = "models/players/_humanoid/_humanoid.gla";
	const char *const name	 = "jk2_humanoid";
	const idStr		  output = idStr( "af/" ) + name + ".af";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: experimental JK2 humanoid AF output already exists" );
		return;
	}

	assetSet_t			  assets;
	assetReference_t	  reference;
	idList<unsigned char> bytes;
	glaView_t			  skeleton;
	if ( !OpenSources( base, assets ) || !assets.Find( source, reference ) ||
		 !assets.Read( reference, bytes, 16u * 1024u * 1024u ) || !skeleton.Open( bytes.Ptr( ), bytes.Num( ) ) ) {
		common->Warning( "jkxQ3Convert: cannot open bounded retail JK2 humanoid GLA" );
		return;
	}
	char hash[ 65 ];
	HashSourceBytes( bytes, hash );
	idFile_Memory generated( "JK2 humanoid AF" );
	generated.Printf( "// Retail GLA SHA-256 %s\n", hash );
	if ( !WriteRavenHumanoidAF( generated, skeleton, name ) ||
		 !PublishGeneratedFile( output, generated.GetDataPtr( ), generated.Length( ) ) ) {
		common->Warning( "jkxQ3Convert: unsupported JK2 humanoid joints or AF output failed" );
		return;
	}
	common->Printf( "jkxQ3Convert: exported experimental unbound JK2 humanoid AF %s (retail GLA SHA-256 %s)\n",
					output.c_str( ), hash );
}

static void ExportJK2Score( const char *base ) {
	const idStr definition = "def/kejim_score.def";
	const idStr sounds	   = "sound/kejim_score.sndshd";
	if ( fileSystem->ReadFile( definition, NULL ) >= 0 || fileSystem->ReadFile( definition + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( sounds, NULL ) >= 0 || fileSystem->ReadFile( sounds + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 score bundle already exists" );
		return;
	}
	assetSet_t			  assets;
	assetReference_t	  reference;
	idList<unsigned char> metadata;
	if ( !OpenSources( base, assets ) || !assets.Find( "ext_data/dms.dat", reference ) ||
		 !assets.Read( reference, metadata, 64u * 1024u ) || metadata.Num( ) == 0 ||
		 memchr( metadata.Ptr( ), 0, metadata.Num( ) ) != NULL ) {
		common->Warning( "jkxQ3Convert: cannot read retail ext_data/dms.dat" );
		return;
	}
	char digest[ 65 ];
	HashSourceBytes( metadata, digest );
	metadata.Append( 0 );
	idDict			  durations;
	idStr			  declarations;
	idStr			  defs = va( "// Retail ext_data/dms.dat SHA-256 %s\n", digest );
	idList<idStr>	  owned;
	uint64_t		  outputBudget = 192u * 1024u * 1024u;
	uint64_t		  workBudget   = bspSettings_t( ).maximumReferences;
	const char *const death		   = "jkx/jk2/music/shared/death";
	bool success = ExportScoreCue( assets, "music/death_music", death, false, durations, declarations, owned,
								   outputBudget, workBudget );
	const char *const maps[] = { "kejim_post", "kejim_base" };
	for ( int map = 0; success && map < 2; ++map ) {
		success = ExportScoreMap( assets, metadata, maps[ map ], death, durations, declarations, defs, owned,
								  outputBudget, workBudget );
	}
	if ( success && PublishGeneratedFile( sounds, declarations.c_str( ), declarations.Length( ) ) ) {
		owned.Append( sounds );
		if ( PublishGeneratedFile( definition, defs.c_str( ), defs.Length( ) ) ) {
			common->Printf( "jkxQ3Convert: exported %d JK2 score cues, authored markers and transition times\n",
							durations.GetNumKeyVals( ) );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 score export failed; incomplete owned outputs removed" );
}

static void ExportJK2SecurityCameras( const char *base ) {
	const idStr definition = "def/security_cameras.def";
	const idStr sounds	   = "sound/security_cameras.sndshd";
	if ( fileSystem->ReadFile( definition, NULL ) >= 0 || fileSystem->ReadFile( definition + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( sounds, NULL ) >= 0 || fileSystem->ReadFile( sounds + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 security camera bundle already exists" );
		return;
	}
	idList<idStr> owned;
	bool success = ExportStaticMd3( base, "models/map_objects/kejim/impcam.md3", "security_camera_head", &owned ) &&
				   ExportStaticMd3( base, "models/map_objects/kejim/impcam_base.md3", "security_camera_base", &owned );
	assetSet_t assets;
	success						   = success && OpenSources( base, assets );
	const char *const source[]	   = { "sound/movers/camera_on.mp3", "sound/movers/camera_off.mp3",
									   "sound/movers/objects/cameramove_lp2.wav" };
	const char *const slots[]	   = { "on", "off", "move" };
	uint64_t		  outputBudget = 4u * 1024u * 1024u;
	uint64_t		  workBudget   = bspSettings_t( ).maximumReferences;
	idStr			  soundDecl;
	idStr			  def = "entityDef security_camera_retail\n{\n\"inherit\" \"security_camera\"\n"
							"\"model\" \"models/jk2/security_camera_head.lwo\"\n";
	for ( int i = 0; success && i < 3; ++i ) {
		assetReference_t reference;
		if ( !assets.Find( source[ i ], reference ) ) {
			common->Warning( "jkxQ3Convert: retail security camera cue unavailable: %s", source[ i ] );
			success =
				i < 2; // Retail source refers to optional enter/exit sounds missing from the installed archive set.
			continue;
		}
		const idStr name = idStr( "security_camera_" ) + slots[ i ];
		const idStr wave = idStr( "sound/jk2/" ) + name + ".wav";
		success			 = ExportResolvedSound( assets, reference, wave, 1024u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			owned.Append( wave );
			soundDecl +=
				va( "%s\n{\n%s%s\n}\n", name.c_str( ), i == 2 ? "looping\nnoRandomStart\n" : "", wave.c_str( ) );
			def += va( "\"snd_security_%s\" \"%s\"\n", slots[ i ], name.c_str( ) );
		}
	}
	def += "}\n";
	if ( success && PublishGeneratedFile( sounds, soundDecl.c_str( ), soundDecl.Length( ) ) ) {
		owned.Append( sounds );
		if ( PublishGeneratedFile( definition, def.c_str( ), def.Length( ) ) ) {
			common->Printf( "jkxQ3Convert: exported JK2 security camera head, base and available authored cues\n" );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 security camera bundle failed; incomplete owned outputs removed" );
}

static void ExportJK2Gonk( const char *base ) {
	const char *const mesh			   = "models/players/gonk/model.glm";
	const char *const skeleton		   = "models/players/gonk/gonk.gla";
	const idStr		  definition	   = "def/gonk_model.def";
	const idStr		  soundDeclaration = "sound/gonk.sndshd";
	if ( fileSystem->ReadFile( definition, NULL ) >= 0 || fileSystem->ReadFile( definition + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( soundDeclaration, NULL ) >= 0 ||
		 fileSystem->ReadFile( soundDeclaration + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 Gonk bundle already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr>	  owned;
	idStr			  sounds;
	const char *const sourceSounds[] = { "sound/chars/gonk/misc/gonktalk1.mp3", "sound/chars/gonk/misc/gonktalk2.mp3",
										 "sound/chars/gonk/misc/death1.mp3",	"sound/chars/gonk/misc/death2.mp3",
										 "sound/chars/gonk/misc/death3.mp3",	"sound/interface/pickup_battery.mp3" };
	uint64_t		  outputBudget	 = 8u * 1024u * 1024u;
	uint64_t		  workBudget	 = bspSettings_t( ).maximumReferences;
	bool			  success		 = true;
	for ( int i = 0; success && i < int( sizeof( sourceSounds ) / sizeof( sourceSounds[ 0 ] ) ); ++i ) {
		const idStr		 sample = idStr( "sound/jk2/gonk_" ) + va( "%d.wav", i );
		assetReference_t source;
		success = ResolveIcarusSound( assets, sourceSounds[ i ], source ) &&
				  ExportResolvedSound( assets, source, sample, 1024u * 1024u, &outputBudget, &workBudget );
		if ( !success ) {
			common->Warning( "jkxQ3Convert: missing or invalid Gonk cue '%s'", sourceSounds[ i ] );
			break;
		}
		owned.Append( sample );
		if ( i == 0 ) {
			sounds += "gonk_chatter\n{\n";
		} else if ( i == 2 ) {
			sounds += "}\njkx_gonk_death\n{\n";
		} else if ( i == 5 ) {
			sounds += "}\njkx_gonk_charge\n{\n";
		}
		sounds += sample + "\n";
	}
	assets.Close( );
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, "gonk", NULL, NULL, "models/players/gonk/model_default.skin", 0.0f, false,
						&owned );
		success = owned.Num( ) > before;
	}
	const char *const clips[]  = { "BOTH_STAND1", "BOTH_WALK1", "BOTH_RUN1" };
	const char *const stems[]  = { "gonk_idle", "gonk_walk", "gonk_run" };
	const float		  speeds[] = { 0.0f, 30.0f, 40.0f };
	for ( int i = 0; success && i < int( sizeof( clips ) / sizeof( clips[ 0 ] ) ); ++i ) {
		const int before = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, stems[ i ], NULL, clips[ i ], NULL, speeds[ i ], false, &owned );
		success = owned.Num( ) > before;
	}
	static const char model[] = "model gonk_model\n{\nmesh models/jk2/gonk.md5mesh\n"
								"channel legs ( *origin )\n"
								"anim idle models/jk2/gonk_idle.md5anim\n"
								"anim walk models/jk2/gonk_walk.md5anim\n"
								"anim run models/jk2/gonk_run.md5anim\n}\n";
	sounds += "}\n";
	if ( success && PublishGeneratedFile( soundDeclaration, sounds.c_str( ), sounds.Length( ) ) ) {
		owned.Append( soundDeclaration );
		if ( PublishGeneratedFile( definition, model, sizeof( model ) - 1 ) ) {
			common->Printf(
				"jkxQ3Convert: exported native JK2 Gonk mesh, idle/walk/run clips and six authored sound samples\n" );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 Gonk bundle failed; incomplete owned outputs removed" );
}

static void ExportJK2InterrogatorMedia( const char *base ) {
	const char *const mesh			   = "models/players/interrogator/model.glm";
	const char *const skeleton		   = "models/players/interrogator/interrogator.gla";
	const char *const skin			   = "models/players/interrogator/model_default.skin";
	const idStr		  definition	   = "def/interrogator_model.def";
	const idStr		  soundDeclaration = "sound/interrogator.sndshd";
	if ( fileSystem->ReadFile( definition, NULL ) >= 0 || fileSystem->ReadFile( definition + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( soundDeclaration, NULL ) >= 0 ||
		 fileSystem->ReadFile( soundDeclaration + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 interrogator bundle already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}

	struct interrogatorCue_t {
		const char *source;
		const char *name;
		bool		loop;
	};

	// Raven asks for absent probe/misc/talk.wav. Preserve the historical retail probe-chatter approximation.
	static const interrogatorCue_t cues[] = {
		{ "sound/chars/interrogator/misc/torture_droid_lp.wav", "hover", true },
		{ "sound/chars/interrogator/misc/torture_droid_inject.mp3", "inject", false },
		{ "sound/chars/interrogator/misc/int_droid_explo.mp3", "death", false },
		{ "sound/chars/mark1/misc/anger.wav", "anger", false },
		{ "sound/chars/probe/misc/probetalk1.mp3", "talk1", false },
		{ "sound/chars/probe/misc/probetalk2.mp3", "talk2", false },
		{ "sound/chars/probe/misc/probetalk3.mp3", "talk3", false } };
	idList<idStr> owned;
	idStr		  sounds;
	idStr		  media;
	uint64_t	  outputBudget = 8u * 1024u * 1024u;
	uint64_t	  workBudget   = bspSettings_t( ).maximumReferences;
	bool		  success	   = true;
	for ( const interrogatorCue_t &cue : cues ) {
		const idStr		 sample = idStr( "sound/jk2/interrogator_" ) + cue.name + ".wav";
		assetReference_t source;
		if ( !ResolveIcarusSound( assets, cue.source, source ) ||
			 !ExportResolvedSound( assets, source, sample, 1024u * 1024u, &outputBudget, &workBudget ) ) {
			common->Warning( "jkxQ3Convert: missing or invalid interrogator cue '%s'", cue.source );
			success = false;
			break;
		}
		owned.Append( sample );
		sounds += va( "interrogator_%s\n{\n%sminDistance 2\nmaxDistance 30.48\n%s\n}\n", cue.name,
					  cue.loop ? "looping\n" : "", sample.c_str( ) );
		media += va( "\"snd_interrogator_%s\" \"interrogator_%s\"\n", cue.name, cue.name );
	}
	assets.Close( );
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, "interrogator", NULL, NULL, skin, 0.0f, false, &owned );
		success = owned.Num( ) > before;
	}
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, "interrogator_idle", NULL, "BOTH_STAND1", NULL, 0.0f, false, &owned );
		success = owned.Num( ) > before;
	}
	idStr model = "model interrogator_model\n{\nmesh models/jk2/interrogator.md5mesh\n"
				  "anim idle models/jk2/interrogator_idle.md5anim\n}\n"
				  "entityDef interrogator_media\n{\n\"model\" \"interrogator_model\"\n";
	model += media;
	model += "}\n";
	if ( success && PublishGeneratedFile( soundDeclaration, sounds.c_str( ), sounds.Length( ) ) ) {
		owned.Append( soundDeclaration );
		if ( PublishGeneratedFile( definition, model.c_str( ), model.Length( ) ) ) {
			common->Printf( "jkxQ3Convert: exported JK2 interrogator mesh, idle and seven cues\n" );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 interrogator bundle failed; incomplete owned outputs removed" );
}

static void ExportJK2ProbeMedia( const char *base ) {
	const char *const mesh			   = "models/players/probe/model.glm";
	const char *const skeleton		   = "models/players/probe/probe.gla";
	const char *const skin			   = "models/players/probe/model_default.skin";
	const idStr		  definition	   = "def/probe_model.def";
	const idStr		  soundDeclaration = "sound/probe.sndshd";
	if ( fileSystem->ReadFile( definition, NULL ) >= 0 || fileSystem->ReadFile( definition + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( soundDeclaration, NULL ) >= 0 ||
		 fileSystem->ReadFile( soundDeclaration + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 probe bundle already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}

	struct probeCue_t {
		const char *source;
		const char *name;
		bool		loop;
	};

	static const probeCue_t cues[] = { { "probedroidloop.wav", "hover", true }, { "anger1.wav", "anger", false },
									   { "fire.mp3", "fire", false },			{ "death1.mp3", "death", false },
									   { "probetalk1.mp3", "talk1", false },	{ "probetalk2.mp3", "talk2", false },
									   { "probetalk3.mp3", "talk3", false } };
	idList<idStr>			owned;
	idStr					sounds;
	idStr					media;
	uint64_t				outputBudget = 8u * 1024u * 1024u;
	uint64_t				workBudget	 = bspSettings_t( ).maximumReferences;
	bool					success		 = true;
	for ( const probeCue_t &cue : cues ) {
		const idStr		 sourceName = idStr( "sound/chars/probe/misc/" ) + cue.source;
		const idStr		 sample		= idStr( "sound/jk2/probe_" ) + cue.name + ".wav";
		assetReference_t source;
		if ( !ResolveIcarusSound( assets, sourceName, source ) ||
			 !ExportResolvedSound( assets, source, sample, 1024u * 1024u, &outputBudget, &workBudget ) ) {
			common->Warning( "jkxQ3Convert: missing or invalid probe cue '%s'", sourceName.c_str( ) );
			success = false;
			break;
		}
		owned.Append( sample );
		sounds += va( "probe_%s\n{\n%sminDistance 2\nmaxDistance 30.48\n%s\n}\n", cue.name, cue.loop ? "looping\n" : "",
					  sample.c_str( ) );
		media += va( "\"snd_probe_%s\" \"probe_%s\"\n", cue.name, cue.name );
	}
	assets.Close( );
	skeletalAttachment_t muzzle = { "*flash", idStr( ), vec3_origin, ang_zero };
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, "probe", NULL, NULL, skin, 0.0f, false, &owned, &muzzle );
		success = owned.Num( ) > before && !muzzle.joint.IsEmpty( );
	}
	idStr			  model		= "model probe_model\n{\nmesh models/jk2/probe.md5mesh\n";
	const char *const clips[]	= { "BOTH_STAND1",	 "BOTH_STAND2",	 "BOTH_PAIN1", "BOTH_RUN1START",
									"BOTH_RUN1STOP", "BOTH_ATTACK1", "BOTH_RUN1" };
	const char *const aliases[] = { "idle", "stand2", "pain", "flight_start", "flight_stop", "attack", "flight" };
	for ( int i = 0; success && i < int( sizeof( clips ) / sizeof( clips[ 0 ] ) ); ++i ) {
		const idStr stem   = idStr( "probe_" ) + aliases[ i ];
		const int	before = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, stem, NULL, clips[ i ], NULL, 0.0f, false, &owned );
		success = owned.Num( ) > before;
		model += va( "anim %s models/jk2/%s.md5anim\n", aliases[ i ], stem.c_str( ) );
	}
	model += "}\nentityDef probe_media\n{\n\"model\" \"probe_model\"\n";
	model += va( "\"probe_muzzle_joint\" \"%s\"\n", muzzle.joint.c_str( ) );
	model += va( "\"probe_muzzle_offset\" \"%.9g %.9g %.9g\"\n", double( muzzle.offset.x ), double( muzzle.offset.y ),
				 double( muzzle.offset.z ) );
	model += media;
	model += "}\n";
	if ( success && PublishGeneratedFile( soundDeclaration, sounds.c_str( ), sounds.Length( ) ) ) {
		owned.Append( soundDeclaration );
		if ( PublishGeneratedFile( definition, model.c_str( ), model.Length( ) ) ) {
			common->Printf( "jkxQ3Convert: exported JK2 probe mesh, muzzle, seven clips and seven cues\n" );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 probe bundle failed; incomplete owned outputs removed" );
}

static void ExportJK2SentryModel( const char *base ) {
	const char *const mesh	   = "models/players/sentry/model.glm";
	const char *const skeleton = "models/players/sentry/sentry.gla";
	const idStr		  output   = "def/sentry_model.def";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 sentry model bundle already exists" );
		return;
	}

	idList<idStr> owned;
	skeletalAttachment_t muzzles[ 3 ] = { { "*flash1", idStr( ), vec3_origin, ang_zero },
										  { "*flash2", idStr( ), vec3_origin, ang_zero },
										  { "*flash03", idStr( ), vec3_origin, ang_zero } };
	ExportSkeletal( base, mesh, skeleton, "sentry", NULL, NULL, "-", 0.0f, false, &owned, muzzles, NULL, NULL,
					int( sizeof( muzzles ) / sizeof( muzzles[ 0 ] ) ) );
	bool			  success	 = owned.Num( ) > 0;
	idStr			  definition = "model sentry_model\n{\nmesh models/jk2/sentry.md5mesh\n";
	const char *const clips[]	 = { "BOTH_STAND1",	  "BOTH_WALK1",		   "BOTH_ATTACK1",
									 "BOTH_POWERUP1", "BOTH_FLY_SHIELDED", "BOTH_SLEEP1" };
	const char *const aliases[]	 = { "idle", "walk", "attack", "powerup", "shield", "sleep" };
	for ( int i = 0; success && i < int( sizeof( clips ) / sizeof( clips[ 0 ] ) ); ++i ) {
		const idStr stem   = idStr( "sentry_" ) + aliases[ i ];
		const int	before = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, stem, NULL, clips[ i ], NULL, 0.0f, false, &owned );
		success = owned.Num( ) > before;
		definition += va( "anim %s models/jk2/%s.md5anim\n", aliases[ i ], stem.c_str( ) );
	}
	definition += "}\nentityDef sentry_muzzles\n{\n";
	for ( int i = 0; i < int( sizeof( muzzles ) / sizeof( muzzles[ 0 ] ) ); ++i ) {
		const skeletalAttachment_t &muzzle = muzzles[ i ];
		definition += va( "\"sentry_muzzle_joint_%d\" \"%s\"\n", i + 1, muzzle.joint.c_str( ) );
		definition += va( "\"sentry_muzzle_offset_%d\" \"%.9g %.9g %.9g\"\n", i + 1, double( muzzle.offset.x ),
						  double( muzzle.offset.y ), double( muzzle.offset.z ) );
	}
	definition += "}\n";
	if ( success && PublishGeneratedFile( output, definition.c_str( ), definition.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported native JK2 sentry mesh and six authored clips\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 sentry model bundle failed; incomplete owned outputs removed" );
}

enum npcVoiceSource_t {
	NPC_VOICE_REGULAR,
	NPC_VOICE_COMBAT,
	NPC_VOICE_EXTRA,
	NPC_VOICE_JEDI,
	NPC_VOICE_SOURCE_COUNT
};

struct npcVoiceCue_t {
	const char		*category;
	const char		*sample;
	npcVoiceSource_t source;
	bool			 numbered;
	bool			 unnumberedFallback = false;
};

static bool ReadNpcVoiceDirectories( const idList<unsigned char> &bytes, const char *profile,
									 idStr ( &directories )[ NPC_VOICE_SOURCE_COUNT ] ) {
	idLexer lexer;
	lexer.SetFlags( LEXFL_NOERRORS | LEXFL_NOWARNINGS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS );
	if ( !lexer.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, "ext_data/npcs.cfg" ) ) {
		return false;
	}
	idToken token;
	bool	found = false;
	while ( lexer.ReadToken( &token ) ) {
		if ( !lexer.ExpectTokenString( "{" ) ) {
			return false;
		}
		if ( token.Icmp( profile ) == 0 ) {
			found = true;
			break;
		}
		if ( !lexer.SkipBracedSection( false ) ) {
			return false;
		}
	}
	if ( !found ) {
		return false;
	}
	const char *const keys[ NPC_VOICE_SOURCE_COUNT ] = { "snd", "sndcombat", "sndextra", "sndjedi" };
	while ( lexer.ReadToken( &token ) ) {
		if ( token == "}" ) {
			if ( directories[ NPC_VOICE_COMBAT ].IsEmpty( ) ) {
				directories[ NPC_VOICE_COMBAT ] = directories[ NPC_VOICE_REGULAR ];
			}
			return !lexer.HadError( ) && !directories[ NPC_VOICE_REGULAR ].IsEmpty( );
		}
		for ( int field = 0; field < NPC_VOICE_SOURCE_COUNT; ++field ) {
			if ( token.Icmp( keys[ field ] ) != 0 ) {
				continue;
			}
			idToken value;
			// Retail NPC definitions can repeat sound fields. The final value wins.
			if ( !lexer.ReadTokenOnLine( &value ) || !ScoreIdentifier( value, directories[ field ] ) ) {
				return false;
			}
			break;
		}
		if ( !lexer.SkipRestOfLine( ) ) {
			return false;
		}
	}
	return false;
}

static bool ExportNpcVoiceCue( assetSet_t &assets, const char *profile, const npcVoiceCue_t &cue,
							   const idStr &directory, idStr &defs, idStr &declarations, idList<idStr> &owned,
							   uint64_t &output, uint64_t &work ) {
	idStr	  waves;
	const int variants = cue.numbered ? 5 : 1;
	for ( int index = 0; !directory.IsEmpty( ) && index < variants + int( cue.unnumberedFallback ); ++index ) {
		const int  variant	= index + 1;
		const bool fallback = index == variants;
		if ( fallback && !waves.IsEmpty( ) ) {
			break;
		}
		idStr sample = cue.sample;
		if ( cue.numbered && !fallback ) {
			sample += va( "%d", variant );
		}
		const idStr		 member = idStr( "sound/chars/" ) + directory + "/misc/" + sample;
		assetReference_t reference;
		if ( !assets.Find( member + ".wav", reference ) && !assets.Find( member + ".mp3", reference ) ) {
			continue;
		}
		const idStr wave = idStr( "sound/jk2/npc_voice/" ) + directory + "/" + sample + ".wav";
		if ( owned.FindIndex( wave ) < 0 ) {
			if ( owned.Num( ) >= 512 ||
				 !ExportResolvedSound( assets, reference, wave, 2u * 1024u * 1024u, &output, &work ) ) {
				return false;
			}
			owned.Append( wave );
		}
		waves += wave + "\n";
	}
	if ( waves.IsEmpty( ) ) {
		common->Printf( "jkxQ3Convert: optional retail NPC voice absent: %s/%s\n", profile, cue.category );
		return true;
	}
	const idStr shader = idStr( "jkx/npc/" ) + profile + "/" + cue.category;
	defs += va( "\"%s\" \"%s\"\n", cue.category, shader.c_str( ) );
	declarations += shader + "\n{\nminDistance 80\nmaxDistance 1200\nvolumeDb 0\n" + waves + "}\n";
	return true;
}

static void ExportJK2NpcVoices( const char *base ) {
	const idStr definition = "def/npc_voices.def";
	const idStr sounds	   = "sound/npc_voices.sndshd";
	if ( fileSystem->ReadFile( definition, NULL ) >= 0 || fileSystem->ReadFile( definition + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( sounds, NULL ) >= 0 || fileSystem->ReadFile( sounds + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 NPC voice bundle already exists" );
		return;
	}
	assetSet_t			  assets;
	assetReference_t	  reference;
	idList<unsigned char> metadata;
	if ( !OpenSources( base, assets ) || !assets.Find( "ext_data/npcs.cfg", reference ) ||
		 !assets.Read( reference, metadata, 512u * 1024u ) || metadata.Num( ) == 0 ||
		 memchr( metadata.Ptr( ), 0, metadata.Num( ) ) != NULL ) {
		common->Warning( "jkxQ3Convert: cannot read retail ext_data/npcs.cfg for NPC voices" );
		return;
	}
	char hash[ 65 ];
	HashSourceBytes( metadata, hash );
	metadata.Append( 0 );
	// Source channels from JK2 cgame cg_players.cpp and game AI_Stormtrooper.cpp.
	const char *const profiles[] = { "stormtrooper", "stofficer", "stcommander", "imperial", "jan", "tavion", "luke" };
	const npcVoiceCue_t cues[]	   = {
		{ "pain25", "pain25", NPC_VOICE_REGULAR, false },	  { "pain50", "pain50", NPC_VOICE_REGULAR, false },
		{ "pain75", "pain75", NPC_VOICE_REGULAR, false },	  { "pain100", "pain100", NPC_VOICE_REGULAR, false },
		{ "falling", "falling1", NPC_VOICE_REGULAR, false },  { "death", "death", NPC_VOICE_REGULAR, true },
		{ "battle", "anger", NPC_VOICE_COMBAT, true },		  { "chase", "chase", NPC_VOICE_EXTRA, true },
		{ "cover", "cover", NPC_VOICE_EXTRA, true },		  { "lost", "lost", NPC_VOICE_EXTRA, true },
		{ "suspicious", "suspicious", NPC_VOICE_EXTRA, true } };
	const npcVoiceCue_t duelistCues[] = {
		{ "pain25", "pain25", NPC_VOICE_REGULAR, false },	 { "pain50", "pain50", NPC_VOICE_REGULAR, false },
		{ "pain75", "pain75", NPC_VOICE_REGULAR, false },	 { "pain100", "pain100", NPC_VOICE_REGULAR, false },
		{ "falling", "falling1", NPC_VOICE_REGULAR, false }, { "death", "death", NPC_VOICE_REGULAR, true },
		{ "taunt", "taunt", NPC_VOICE_JEDI, true, true },	 { "battle", "jdetected", NPC_VOICE_JEDI, true },
		{ "chase", "jchase", NPC_VOICE_JEDI, true },		 { "lost", "jlost", NPC_VOICE_JEDI, true },
		{ "combat", "combat", NPC_VOICE_JEDI, true },		 { "deflect", "deflect", NPC_VOICE_JEDI, true },
		{ "confuse", "confuse", NPC_VOICE_JEDI, true },		 { "victory", "victory", NPC_VOICE_COMBAT, true },
		{ "pushed", "pushed", NPC_VOICE_COMBAT, true },		 { "jump", "jump1", NPC_VOICE_REGULAR, false },
		{ "land", "land1", NPC_VOICE_REGULAR, false },		 { "choke", "choke", NPC_VOICE_REGULAR, true },
		{ "gasp", "gasp", NPC_VOICE_REGULAR, false },		 { "pushfail", "pushfail", NPC_VOICE_JEDI, false } };
	idStr		  defs = va( "// Retail ext_data/npcs.cfg SHA-256 %s\n", hash );
	idStr		  declarations;
	idList<idStr> owned;
	uint64_t	  output  = 64u * 1024u * 1024u;
	uint64_t	  work	  = bspSettings_t( ).maximumReferences;
	bool		  success = true;
	for ( const char *profile : profiles ) {
		idStr directories[ NPC_VOICE_SOURCE_COUNT ];
		if ( !ReadNpcVoiceDirectories( metadata, profile, directories ) ) {
			common->Warning( "jkxQ3Convert: missing or invalid JK2 NPC profile '%s'", profile );
			success = false;
			break;
		}
		defs += va( "entityDef voice_%s\n{\n", profile );
		const bool duelist = idStr::Cmp( profile, "tavion" ) == 0 || idStr::Cmp( profile, "luke" ) == 0;
		if ( duelist ) {
			defs += "\"combat_chatter\" \"taunt\"\n";
			defs += "\"debounce_min\" \"5000\"\n\"debounce_max\" \"10000\"\n\"team_debounce\" \"6000\"\n";
		}
		const npcVoiceCue_t *selectedCues = duelist ? duelistCues : cues;
		const int			 cueCount	  = duelist ? int( sizeof( duelistCues ) / sizeof( duelistCues[ 0 ] ) )
													: int( sizeof( cues ) / sizeof( cues[ 0 ] ) );
		for ( int cueIndex = 0; cueIndex < cueCount; ++cueIndex ) {
			const npcVoiceCue_t &cue = selectedCues[ cueIndex ];
			if ( !ExportNpcVoiceCue( assets, profile, cue, directories[ cue.source ], defs, declarations, owned, output,
									 work ) ) {
				success = false;
				break;
			}
		}
		defs += "}\n";
		if ( !success ) {
			break;
		}
	}
	if ( success && !declarations.IsEmpty( ) &&
		 PublishGeneratedFile( sounds, declarations.c_str( ), declarations.Length( ) ) ) {
		const int samples = owned.Num( );
		owned.Append( sounds );
		if ( PublishGeneratedFile( definition, defs.c_str( ), defs.Length( ) ) ) {
			common->Printf( "jkxQ3Convert: exported %d native JK2 NPC voice profiles and %d retail samples\n",
							int( sizeof( profiles ) / sizeof( profiles[ 0 ] ) ), samples );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 NPC voice export failed; incomplete owned outputs removed" );
}

static void ExportJK2SentrySounds( const char *base ) {
	const idStr output = "sound/sentry.sndshd";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 sentry sound bundle already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	const char *const sources[] = { "sentry_hover_1_lp.wav",
									"sentry_hover_2_lp.wav",
									"sentry_shield_open.mp3",
									"sentry_shield_close.mp3",
									"sentry_pain.mp3",
									"sentry_explo.mp3",
									"talk1.wav",
									"talk2.wav",
									"talk3.wav" };
	const char *const names[]	= { "hover_idle", "hover_combat", "shield_open", "shield_close", "pain",
									"death",	  "talk1",		  "talk2",		 "talk3" };
	idList<idStr>	  owned;
	idStr			  declaration;
	uint64_t		  outputBudget = 8u * 1024u * 1024u;
	uint64_t		  workBudget   = bspSettings_t( ).maximumReferences;
	bool			  success	   = true;
	for ( int i = 0; success && i < int( sizeof( sources ) / sizeof( sources[ 0 ] ) ); ++i ) {
		const idStr		 source = idStr( "sound/chars/sentry/misc/" ) + sources[ i ];
		const idStr		 name	= idStr( "sentry_" ) + names[ i ];
		const idStr		 sample = idStr( "sound/jk2/" ) + name + ".wav";
		assetReference_t reference;
		success = ResolveIcarusSound( assets, source, reference ) &&
				  ExportResolvedSound( assets, reference, sample, 1024u * 1024u, &outputBudget, &workBudget, i >= 6 );
		if ( !success ) {
			common->Warning( "jkxQ3Convert: cannot export sentry sound '%s'", source.c_str( ) );
			break;
		}
		owned.Append( sample );
		if ( i < 6 ) {
			declaration += name + "\n{\n";
			if ( i < 2 ) {
				declaration += "looping\n";
			}
			declaration += sample + "\n}\n";
		} else {
			if ( i == 6 ) {
				declaration += "sentry_chatter\n{\n";
			}
			declaration += sample + "\n";
		}
	}
	declaration += "}\n";
	if ( success && PublishGeneratedFile( output, declaration.c_str( ), declaration.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported nine JK2 sentry sounds and seven native sound shaders\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 sentry sound export failed; incomplete owned outputs removed" );
}

static void ExportJK2BaseMouse( const char *base ) {
	const idStr output = "def/base_mouse.def";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: Base mouse bundle output already exists" );
		return;
	}
	idList<idStr> owned;
	const char		 definition[]  = "entityDef mouse_droid\n{\n"
									 "\"spawnclass\" \"jkxMouseDroid\"\n"
									 "\"model\" \"models/jk2/base_mouse.lwo\"\n"
									 "\"mins\" \"-8 -8 0\"\n"
									 "\"maxs\" \"8 8 16\"\n"
									 "\"health\" \"10\"\n}\n";
	const idStr		 motor		   = "sound/jk2/mouse_motor.wav";
	const idStr		 soundDecl	   = "sound/mouse_motor.sndshd";
	const char		 declaration[] = "mouse_motor\n{\nlooping\n"
									 "sound/jk2/mouse_motor.wav\n}\n";
	assetSet_t		 assets;
	assetReference_t reference;
	if ( !OpenSources( base, assets ) ||
		 !ResolveIcarusSound( assets, "sound/chars/mouse/misc/mouse_lp.wav", reference ) ||
		 fileSystem->ReadFile( motor, NULL ) >= 0 || fileSystem->ReadFile( soundDecl, NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: mouse motor source missing or outputs already exist" );
		return;
	}
	bool success = ExportResolvedSound( assets, reference, motor );
	if ( success ) {
		owned.Append( motor );
		success = PublishGeneratedFile( soundDecl, declaration, sizeof( declaration ) - 1 );
	}
	if ( success ) {
		owned.Append( soundDecl );
		success = ExportStaticMd3( base, "models/players/mouse/lower.md3", "base_mouse", &owned ) &&
				  PublishGeneratedFile( output, definition, sizeof( definition ) - 1 );
	}
	if ( success ) {
		common->Printf( "jkxQ3Convert: exported native JK2 Base mouse bundle\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 Base mouse bundle failed; incomplete owned outputs removed" );
}

static void ProcAreaInfo( const idCmdArgs &args ) {
	const char				*crcArg = args.Argv( 3 );
	char					*end;
	const unsigned long long crc = strtoull( crcArg, &end, 10 );
	if ( *crcArg < '0' || *crcArg > '9' || *end != '\0' || crc > UINT32_MAX ) {
		common->Warning( "jkxQ3Convert: expected unsigned native map geometry CRC" );
		return;
	}
	double point[ 3 ];
	for ( int axis = 0; axis < 3; ++axis ) {
		const char *arg = args.Argv( axis + 4 );
		point[ axis ]	= strtod( arg, &end );
		if ( end == arg || *end != '\0' ) {
			common->Warning( "jkxQ3Convert: expected finite point coordinates" );
			return;
		}
	}
	idFileLocal file( fileSystem->OpenExplicitFileRead( args.Argv( 2 ) ) );
	if ( static_cast<idFile *>( file ) == NULL ) {
		common->Warning( "jkxQ3Convert: cannot open native PROC '%s'", args.Argv( 2 ) );
		return;
	}
	procAreaView_t		 view;
	procAreaDiagnostic_t diagnostic;
	idList<procAreaBounds_t> bounds;
	const bool				 includeBounds = args.Argc( ) == 8;
	if ( !ReadProcAreas( *static_cast<idFile *>( file ), uint32_t( crc ), bspSettings_t( ), view, diagnostic,
						 includeBounds ? &bounds : NULL ) ) {
		common->Warning( "jkxQ3Convert: native PROC ownership rejected (error %d, node %d)", int( diagnostic.error ),
						 diagnostic.sourceNode );
		return;
	}
	const int area = view.AreaAt( point );
	if ( area == procAreaView_t::INVALID ) {
		common->Warning( "jkxQ3Convert: expected finite point coordinates" );
		return;
	}
	common->Printf( "jkxQ3Convert: native PROC ownership: %d areas, %d nodes, depth %d, point area %d (-1 = solid)\n",
					view.AreaCount( ), view.NodeCount( ), diagnostic.depth, area );
	for ( int index = 0; index < bounds.Num( ); ++index ) {
		const procAreaBounds_t &box = bounds[ index ];
		if ( !box.hasVertices ) {
			common->Printf( "jkxQ3Convert: native PROC area %d has no vertices\n", index );
			continue;
		}
		common->Printf( "jkxQ3Convert: native PROC area %d raw bounds (%g %g %g) (%g %g %g)\n", index,
						double( box.minimum[ 0 ] ), double( box.minimum[ 1 ] ), double( box.minimum[ 2 ] ),
						double( box.maximum[ 0 ] ), double( box.maximum[ 1 ] ), double( box.maximum[ 2 ] ) );
	}
}

static bool GridPathExists( const idStr &path ) {
	idFileLocal file( fileSystem->OpenFileRead( path.c_str( ), false ) );
	return static_cast<idFile *>( file ) != NULL;
}

static bool SourceAmbientBounds( const idStr &map, uint32_t crc, const procAreaView_t &ownership,
								 idList<procAreaBounds_t> &bounds ) {
	if ( sessLocal.IsMapSpawned( ) || renderSystem == NULL ) {
		common->Warning( "jkxQ3Convert: source grid export requires an isolated client at the menu" );
		return false;
	}
	idRenderWorld *allocated = renderSystem->AllocRenderWorld( );
	if ( allocated == NULL ) {
		return false;
	}
	idRenderWorldLocal &world = *static_cast<idRenderWorldLocal *>( allocated );
	bool				success =
		world.InitFromMap( map.c_str( ) ) && world.mapFileCRC == crc && world.NumAreas( ) == ownership.AreaCount( );
	if ( success ) {
		bounds.SetNum( world.NumAreas( ) );
		for ( int area = 0; area < bounds.Num( ); ++area ) {
			const idBounds &renderBounds = world.portalAreas[ area ].globalBounds;
			if ( renderBounds.IsCleared( ) || !bounds[ area ].AddVertex( renderBounds[ 0 ].ToFloatPtr( ) ) ||
				 !bounds[ area ].AddVertex( renderBounds[ 1 ].ToFloatPtr( ) ) ) {
				common->Warning( "jkxQ3Convert: native render area %d has no usable model bounds", area );
				success = false;
				break;
			}
		}
	}
	renderSystem->FreeRenderWorld( allocated );
	return success;
}

static bool PublishSourceAmbientGrid( const idStr &map, const sourceGridView_t &grid, const procAreaView_t &ownership,
									  const idList<sourceGridAreaPlan_t> &plans, const bspSettings_t &limits,
									  uint64_t &work, uint32_t crc, const char *sourceHash ) {
	idList<idStr> outputs;
	outputs.SetNum( plans.Num( ) * 3 + 1 );
	const int metadataIndex	 = outputs.Num( ) - 1;
	outputs[ metadataIndex ] = map + ".lightgrid";
	if ( GridPathExists( map + ".lightgridpack" ) || GridPathExists( map + ".lightgridpack.pending" ) ) {
		common->Warning( "jkxQ3Convert: an existing native grid pack would take precedence" );
		return false;
	}
	for ( int area = 0; area < plans.Num( ); ++area ) {
		const idStr prefix		= va( "env/%s/area%d_lightgrid_", map.c_str( ), area );
		outputs[ area * 3 ]		= prefix + "amb.tga";
		outputs[ area * 3 + 1 ] = prefix + "vis.tga";
		outputs[ area * 3 + 2 ] = prefix + "pos.tga";
	}
	for ( int i = 0; i < outputs.Num( ); ++i ) {
		idStr pending = outputs[ i ] + ".pending";
		idStr dds	  = outputs[ i ];
		dds.SetFileExtension( "dds" );
		if ( GridPathExists( outputs[ i ] ) || GridPathExists( pending ) ||
			 ( i != metadataIndex && ( GridPathExists( dds ) || GridPathExists( idStr( "dds/" ) + dds ) ) ) ) {
			common->Warning( "jkxQ3Convert: existing source grid output or image alias for %s", outputs[ i ].c_str( ) );
			return false;
		}
	}

	const idStr	 metadataPending = outputs[ metadataIndex ] + ".pending";
	idList<bool> staged;
	staged.SetNum( outputs.Num( ) );
	for ( int i = 0; i < staged.Num( ); ++i ) {
		staged[ i ] = false;
	}
	int	 total		= 0;
	int	 valid		= 0;
	int	 validBlack = 0;
	bool success	= false;
	{
		idFileLocal metadata( fileSystem->OpenFileWrite( metadataPending.c_str( ) ) );
		staged[ metadataIndex ] = static_cast<idFile *>( metadata ) != NULL;
		if ( staged[ metadataIndex ] ) {
			success = metadata->WriteFloatString( "LGRID 8\n// source ambient SHA-256 %s, native geometry CRC %u\n",
												  sourceHash, crc ) > 0;
		}
		for ( int area = 0; area < plans.Num( ) && success; ++area ) {
			const int	first			  = area * 3;
			const idStr ambientPending	  = outputs[ first ] + ".pending";
			const idStr visibilityPending = outputs[ first + 1 ] + ".pending";
			const idStr positionPending	  = outputs[ first + 2 ] + ".pending";
			idFileLocal ambient( fileSystem->OpenFileWrite( ambientPending.c_str( ) ) );
			idFileLocal visibility( fileSystem->OpenFileWrite( visibilityPending.c_str( ) ) );
			idFileLocal position( fileSystem->OpenFileWrite( positionPending.c_str( ) ) );
			staged[ first ]		= static_cast<idFile *>( ambient ) != NULL;
			staged[ first + 1 ] = static_cast<idFile *>( visibility ) != NULL;
			staged[ first + 2 ] = static_cast<idFile *>( position ) != NULL;
			sourceGridAreaStats_t stats;
			success = staged[ first ] && staged[ first + 1 ] && staged[ first + 2 ] &&
					  WriteSourceAmbientArea( grid, ownership, area, plans[ area ], limits, work, *metadata, *ambient,
											  *visibility, *position, stats ) &&
					  ambient->Sync( ) && visibility->Sync( ) && position->Sync( );
			total += plans[ area ].probeCount;
			valid += stats.valid;
			validBlack += stats.validBlack;
		}
		success = success && valid > 0 && metadata->Sync( );
	}

	// The isolated writable profile is exclusive to this invocation. Publish the
	// metadata last so an incomplete atlas set cannot become a usable grid.
	int promoted = 0;
	for ( ; success && promoted < outputs.Num( ); ++promoted ) {
		const idStr pending = outputs[ promoted ] + ".pending";
		if ( GridPathExists( outputs[ promoted ] ) ||
			 !fileSystem->PromoteFile( pending.c_str( ), outputs[ promoted ].c_str( ) ) ) {
			success = false;
			break;
		}
		staged[ promoted ] = false;
	}
	if ( !success ) {
		bool cleaned = true;
		for ( int i = 0; i < outputs.Num( ); ++i ) {
			const idStr pending = outputs[ i ] + ".pending";
			if ( staged[ i ] ) {
				cleaned &= fileSystem->RemoveFileChecked( pending.c_str( ) );
			}
			if ( i < promoted ) {
				cleaned &= fileSystem->RemoveFileChecked( outputs[ i ].c_str( ) );
			}
		}
		common->Warning( "jkxQ3Convert: source ambient export failed (probes %d, valid %d, cleanup %s)", total, valid,
						 cleaned ? "complete" : "incomplete" );
		return false;
	}
	common->Printf(
		"jkxQ3Convert: wrote source ambient grid %s (%d areas, %d/%d valid probes, %d black-floor probes)\n",
		outputs[ metadataIndex ].c_str( ), plans.Num( ), valid, total, validBlack );
	return true;
}

static void WriteSourceAmbientGrid( const idCmdArgs &args, const bspView_t &bsp, const unsigned char *bytes, int length,
									const bspSettings_t &limits ) {
	char normalized[ 512 ];
	int	 budget;
	if ( !archiveView_t::Normalize( args.Argv( 3 ), normalized ) || strcmp( normalized, args.Argv( 3 ) ) != 0 ||
		 idStr::Cmpn( normalized, "maps/q3convert/", 15 ) != 0 || strchr( normalized, '.' ) != NULL ||
		 !ModelIndex( args.Argv( 4 ), 65537, budget ) || budget == 0 ) {
		common->Warning(
			"jkxQ3Convert: expected a normalized maps/q3convert/ path without extension and probe budget 1..65536" );
		return;
	}
	const idStr map = normalized;
	if ( GridPathExists( map + ".lightgrid" ) || GridPathExists( map + ".lightgrid.pending" ) ||
		 GridPathExists( map + ".lightgridpack" ) || GridPathExists( map + ".lightgridpack.pending" ) ) {
		common->Warning( "jkxQ3Convert: existing grid metadata or pack for the target map" );
		return;
	}
	idStr alternateProc = map;
	alternateProc.SetFileExtension( MD5R_PROC_FILE_EXT );
	const idStr classicProc = map + ".proc";
	const idStr nativeMap	= map + ".map";
	if ( GridPathExists( alternateProc ) || GridPathExists( alternateProc + Lexer::sCompiledFileSuffix ) ||
		 GridPathExists( classicProc + Lexer::sCompiledFileSuffix ) ||
		 GridPathExists( nativeMap + Lexer::sCompiledFileSuffix ) ) {
		common->Warning( "jkxQ3Convert: alternate compiled inputs can override the verified classic map or PROC" );
		return;
	}
	unsigned char digest[ idCrypto::SHA256_DIGEST_BYTES ];
	idCrypto::SHA256( bytes, size_t( length ), digest );
	char		sourceHash[ sizeof( digest ) * 2 + 1 ];
	const char *digits = "0123456789abcdef";
	for ( int i = 0; i < int( sizeof( digest ) ); ++i ) {
		sourceHash[ i * 2 ]		= digits[ digest[ i ] >> 4 ];
		sourceHash[ i * 2 + 1 ] = digits[ digest[ i ] & 15 ];
	}
	sourceHash[ sizeof( digest ) * 2 ] = '\0';
	{
		const idStr sidecar = map + ".entities.json";
		idFileLocal input( fileSystem->OpenFileRead( sidecar.c_str( ), false ) );
		char		header[ 256 ];
		const int	read = static_cast<idFile *>( input ) != NULL ? input->Read( header, sizeof( header ) - 1 ) : 0;
		if ( read > 0 ) {
			header[ read ] = '\0';
		}
		const idStr expected = va( "\"sourceBspSha256\":\"%s\"", sourceHash );
		if ( read <= 0 || strstr( header, expected.c_str( ) ) == NULL ) {
			common->Warning( "jkxQ3Convert: source BSP does not match target converter provenance" );
			return;
		}
	}
	uint32_t crc;
	{
		idMapFile native;
		const int mapBytes = fileSystem->ReadFile( map + ".map", NULL );
		if ( mapBytes <= 0 || mapBytes > 128 * 1024 * 1024 || !native.Parse( map.c_str( ), true, false, false ) ) {
			common->Warning( "jkxQ3Convert: cannot parse the target native map %s", map.c_str( ) );
			return;
		}
		crc = native.GetGeometryCRC( );
	}
	procAreaView_t			 ownership;
	procAreaDiagnostic_t	 diagnostic;
	idList<procAreaBounds_t> compiledBounds;
	{
		const idStr	  proc = map + ".proc";
		idFileLocal	  file( fileSystem->OpenFileRead( proc.c_str( ), false ) );
		bspSettings_t procLimits = limits;
		procLimits.memoryLimit -= length;
		if ( static_cast<idFile *>( file ) == NULL ||
			 !ReadProcAreas( *file, crc, procLimits, ownership, diagnostic, &compiledBounds ) ) {
			common->Warning( "jkxQ3Convert: cannot verify target native PROC (error %d)", int( diagnostic.error ) );
			return;
		}
	}
	for ( int area = 0; area < compiledBounds.Num( ); ++area ) {
		if ( !compiledBounds[ area ].hasVertices ) {
			common->Warning( "jkxQ3Convert: native area %d has no compiled vertices", area );
			return;
		}
	}
	compiledBounds.Clear( );
	idList<procAreaBounds_t> bounds;
	if ( !SourceAmbientBounds( map, crc, ownership, bounds ) ) {
		common->Warning( "jkxQ3Convert: cannot match the target renderer world to the verified PROC" );
		return;
	}

	entityView_t	 entities;
	sourceGridView_t grid;
	uint64_t		 work = limits.maximumReferences;
	if ( !entities.Open( bsp ) || !grid.Open( bsp, entities, limits, work ) ) {
		common->Warning( "jkxQ3Convert: cannot decode source ambient grid (error %d)", int( grid.Error( ) ) );
		return;
	}
	bspSettings_t  writerLimits = limits;
	const uint64_t occupied		= uint64_t( length ) + entities.MemoryBytes( ) + ownership.StorageBytes( ) +
								  uint64_t( bounds.NumAllocated( ) ) * sizeof( procAreaBounds_t );
	if ( occupied >= writerLimits.memoryLimit ) {
		common->Warning( "jkxQ3Convert: source grid export exceeded its working memory budget" );
		return;
	}
	writerLimits.memoryLimit -= size_t( occupied );
	idList<sourceGridAreaPlan_t> plans;
	if ( !PlanSourceAmbientGrid( bounds, grid.Layout( ), budget, writerLimits, plans ) ) {
		common->Warning( "jkxQ3Convert: cannot plan source ambient grid within the requested probe budget" );
		return;
	}
	PublishSourceAmbientGrid( map, grid, ownership, plans, writerLimits, work, crc, sourceHash );
}

static void ExportForceLightningAsset( const char *base ) {
	const char *image	 = "textures/jk2/force_lightning.jpg";
	const char *material = "materials/jk2/force_lightning.mtr";
	const char *shader	 = "jkx/force/lightning";
	if ( !RefreshFileSlotAvailable( image ) || !RefreshFileSlotAvailable( material ) ||
		 declManager->FindMaterial( shader, false ) != NULL ) {
		common->Warning( "jkxQ3Convert: Force lightning asset output or material name already exists" );
		return;
	}
	assetSet_t			  assets;
	assetReference_t	  source;
	idList<unsigned char> bytes;
	if ( !OpenSources( base, assets ) || !assets.Find( "gfx/misc/lightning3.jpg", source ) ||
		 !assets.Read( source, bytes, 1024u * 1024u ) || !PublishGeneratedFile( image, bytes.Ptr( ), bytes.Num( ) ) ) {
		common->Warning( "jkxQ3Convert: cannot export retail Force lightning texture" );
		return;
	}
	const idStr declaration = va( "%s\n{\ntranslucent\nnoShadows\ntwoSided\n"
								  "{\nblend add\nmap %s\nscroll time * 3, 0\ncolored\n}\n}\n",
								  shader, image );
	if ( !PublishGeneratedFile( material, declaration.c_str( ), declaration.Length( ) ) ) {
		fileSystem->RemoveFileChecked( image );
		common->Warning( "jkxQ3Convert: cannot export native Force lightning material" );
		return;
	}
	const idMaterial *verified =
		DeclManager_RegisterFile( material, DECL_MATERIAL ) ? declManager->FindMaterial( shader, false ) : NULL;
	if ( verified == NULL || verified->TestMaterialFlag( MF_DEFAULTED ) ||
		 idStr::Icmp( verified->GetFileName( ), material ) != 0 ) {
		fileSystem->RemoveFileChecked( material );
		fileSystem->RemoveFileChecked( image );
		common->Warning( "jkxQ3Convert: native Force lightning material did not parse" );
		return;
	}
	common->Printf( "jkxQ3Convert: exported native Force lightning using retail lightning3 texture\n" );
}

static void ExportGeneratorSparks( const char *base ) {
	const idStr image		   = "textures/jk2/generator_sparks.jpg";
	const idStr material	   = "materials/jk2/generator_sparks.mtr";
	const idStr effect		   = "effects/jk2/generator_sparks.fx";
	const char	materialText[] = "jkx/generator/sparks\n{\ntranslucent\nnoShadows\ntwoSided\n"
								 "{ blend add map textures/jk2/generator_sparks.jpg colored }\n}\n";
	const char	effectText[]   = "effect effects/jk2/generator_sparks\n{\nsize 128\n"
								 "spawner \"arc\" { count 1,1 locked electricity { duration 0.15,0.225 blend add "
								 "fork 1 jitterRate 0.04 jitterSize 3,5,5 material \"jkx/generator/sparks\"\n"
								 "start { size { point 5 } tint { point 1,1,1 } fade { point 1 } "
								 "length { line 0,0,0,0,0,0 useEndOrigin } }\n"
								 "motion { size { envelope linear } fade { envelope linear } }\n"
								 "end { size { point 1 } fade { point 0 } } } } }\n";
	const idStr paths[]		   = { image, material, effect };
	for ( const idStr &path : paths ) {
		if ( fileSystem->ReadFile( path, NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: generator sparks output already exists: %s", path.c_str( ) );
			return;
		}
	}
	assetSet_t			  assets;
	assetReference_t	  source;
	idList<unsigned char> bytes;
	if ( !OpenSources( base, assets ) || !assets.Find( "gfx/misc/blueline.jpg", source ) ||
		 !assets.Read( source, bytes, 1024u * 1024u ) ) {
		common->Warning( "jkxQ3Convert: missing retail generator spark image" );
		return;
	}
	if ( PublishGeneratedFile( image, bytes.Ptr( ), bytes.Num( ) ) &&
		 PublishGeneratedFile( material, materialText, sizeof( materialText ) - 1 ) &&
		 PublishGeneratedFile( effect, effectText, sizeof( effectText ) - 1 ) &&
		 DeclManager_RegisterFile( material, DECL_MATERIAL ) && DeclManager_RegisterFile( effect, DECL_EFFECT ) ) {
		const idDecl *decl = declManager->FindType( DECL_EFFECT, "effects/jk2/generator_sparks", false );
		if ( decl != NULL && decl->GetState( ) != DS_DEFAULTED ) {
			common->Printf( "jkxQ3Convert: exported generator sparks using the retail blueLine texture\n" );
			return;
		}
	}
	for ( const idStr &path : paths ) {
		fileSystem->RemoveFileChecked( path );
	}
	common->Warning( "jkxQ3Convert: could not export generator sparks" );
}

static void ExportFixedBeamAsset( const char *base, bool coreBeam = false ) {
	const idStr image		= coreBeam ? "textures/jk2/core_beam.jpg" : "textures/jk2/target_beam.jpg";
	const idStr material	= coreBeam ? "materials/jk2/core_beam.mtr" : "materials/jk2/target_beam.mtr";
	const char *shader		= coreBeam ? "jkx/target_beam/core" : "jkx/target_beam/red";
	const char *retailImage = coreBeam ? "gfx/misc/whiteline2.jpg" : "gfx/effects/redline.jpg";
	if ( fileSystem->ReadFile( image, NULL ) >= 0 || fileSystem->ReadFile( image + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( material, NULL ) >= 0 || fileSystem->ReadFile( material + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: fixed beam asset output already exists" );
		return;
	}
	assetSet_t			  assets;
	assetReference_t	  source;
	idList<unsigned char> bytes;
	if ( !OpenSources( base, assets ) || !assets.Find( retailImage, source ) ||
		 !assets.Read( source, bytes, 1024u * 1024u ) || !PublishGeneratedFile( image, bytes.Ptr( ), bytes.Num( ) ) ) {
		common->Warning( "jkxQ3Convert: cannot export retail fixed beam texture" );
		return;
	}
	const idStr declaration = va( "%s\n{\ntranslucent\nnoShadows\ntwoSided\n"
								  "{\nblend add\nmap %s\nclamp\n%s}\n}\n",
								  shader, image.c_str( ), coreBeam ? "colored\n" : "" );
	if ( !PublishGeneratedFile( material, declaration.c_str( ), declaration.Length( ) ) ) {
		fileSystem->RemoveFileChecked( image );
		common->Warning( "jkxQ3Convert: cannot export native fixed beam material" );
		return;
	}
	const idMaterial *verified =
		DeclManager_RegisterFile( material, DECL_MATERIAL ) ? declManager->FindMaterial( shader, false ) : NULL;
	if ( verified == NULL || verified->TestMaterialFlag( MF_DEFAULTED ) ||
		 idStr::Icmp( verified->GetFileName( ), material ) != 0 ) {
		fileSystem->RemoveFileChecked( material );
		fileSystem->RemoveFileChecked( image );
		common->Warning( "jkxQ3Convert: native fixed beam material did not parse" );
		return;
	}
	if ( coreBeam ) {
		common->Printf( "jkxQ3Convert: exported core beam using retail whiteLine2 texture\n" );
	} else {
		common->Printf( "jkxQ3Convert: exported native fixed beam using retail redline texture\n" );
	}
}

static bool PublishBespinLightLayout( const char *inputStem, const char *outputStem, const char *hash,
									  const retainedLightSet_t &lights, const bespinLightLayout_t &layout,
									  const bspSettings_t &limits ) {
	if ( !idGameDirPolicy::IsPortableSegment( inputStem ) || !idGameDirPolicy::IsPortableSegment( outputStem ) ||
		 strchr( inputStem, '.' ) != NULL || strchr( outputStem, '.' ) != NULL || strlen( inputStem ) > 100 ||
		 strlen( outputStem ) > 100 || idStr::Icmp( inputStem, outputStem ) == 0 ) {
		return false;
	}
	const idStr inputBase		= idStr( "maps/q3convert/" ) + inputStem;
	const idStr outputBase		= idStr( "maps/q3convert/" ) + outputStem;
	const idStr map				= outputBase + ".map";
	const idStr material		= idStr( "materials/jk2/" ) + outputStem + "_direct_lights.mtr";
	const idStr pendingMap		= map + ".pending";
	const idStr pendingMaterial = material + ".pending";
	if ( !RefreshFileSlotAvailable( map ) || !RefreshFileSlotAvailable( material ) ||
		 !RefreshCompanionSlotsAvailable( outputBase ) || GridPathExists( outputBase + ".proc" ) ||
		 GridPathExists( outputBase + ".cm" ) || GridPathExists( outputBase + ".lightgridpack" ) ||
		 GridPathExists( map + Lexer::sCompiledFileSuffix ) ) {
		return false;
	}
	const idStr header = va( "{\n\"version\":1,\n\"stringEncoding\":\"source-bytes-as-U+0000-U+00FF\",\n"
							 "\"sourceBspSha256\":\"%s\",",
							 hash );
	{
		idFileLocal provenance( fileSystem->OpenFileRead( inputBase + ".entities.json", false ) );
		char		prefix[ 256 ];
		if ( static_cast<idFile *>( provenance ) == NULL ||
			 provenance->Read( prefix, header.Length( ) ) != header.Length( ) ||
			 memcmp( prefix, header.c_str( ), header.Length( ) ) != 0 ) {
			return false;
		}
	}
	idList<char> original;
	{
		idFileLocal input( fileSystem->OpenFileRead( inputBase + ".map", false ) );
		const int	size = static_cast<idFile *>( input ) != NULL ? input->Length( ) : 0;
		if ( size <= 0 || size > 64 * 1024 * 1024 || uint64_t( size ) * 2 + 65536 > limits.memoryLimit ) {
			return false;
		}
		original.SetNum( size );
		if ( input->Read( original.Ptr( ), size ) != size ) {
			return false;
		}
	}
	const idStr		  sourcePrefix = idStr( "lights/jk2/" ) + inputStem;
	const idMaterial *bakeMaterial = declManager->FindMaterial( sourcePrefix + "/bake_point", false );
	if ( bakeMaterial == NULL || bakeMaterial->TestMaterialFlag( MF_DEFAULTED ) ) {
		return false;
	}
	mapSettings_t settings;
	settings.geometry.limits	= limits;
	settings.retainedLights		= &lights;
	settings.bakeOnlyPoints		= true;
	settings.surfaceLightPrefix = sourcePrefix.c_str( );
	mapReport_t report;
	if ( !ValidateBespinBakeMap( original.Ptr( ), original.Num( ), settings, report ) ) {
		return false;
	}
	const idStr directPrefix = idStr( "lights/jk2/" ) + outputStem;
	bool		success;
	{
		idFileLocal candidate( fileSystem->OpenFileWrite( pendingMap ) );
		idFileLocal decl( fileSystem->OpenFileWrite( pendingMaterial ) );
		success = static_cast<idFile *>( candidate ) != NULL && static_cast<idFile *>( decl ) != NULL &&
				  candidate->Write( original.Ptr( ), original.Num( ) ) == original.Num( ) &&
				  WriteBespinDirectLights( *candidate, *decl, layout, directPrefix.c_str( ), settings, report ) &&
				  candidate->Sync( ) && decl->Sync( );
	}
	idList<idStr> owned;
	if ( success && fileSystem->PromoteFile( pendingMaterial, material ) ) {
		owned.Append( material );
		const idMaterial *directMaterial = DeclManager_RegisterFile( material, DECL_MATERIAL )
											   ? declManager->FindMaterial( directPrefix + "/live_direct", false )
											   : NULL;
		if ( directMaterial != NULL && !directMaterial->TestMaterialFlag( MF_DEFAULTED ) &&
			 idStr::Icmp( directMaterial->GetFileName( ), material ) == 0 &&
			 CopyRefreshCompanions( inputBase, outputBase, owned ) && fileSystem->PromoteFile( pendingMap, map ) ) {
			common->Printf( "jkxQ3Convert: wrote Bespin direct layout %s; compile fresh shadow data before use\n",
							map.c_str( ) );
			return true;
		}
	}
	fileSystem->RemoveFileChecked( pendingMap );
	fileSystem->RemoveFileChecked( pendingMaterial );
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	return false;
}

struct bespinRankTrace_t {
	const worldTriangleTrace_t &triangles;
	const bspSettings_t		   &limits;
};

static bool TraceBespinReceiver( void *context, const bespinReceiver_t &receiver, const float emitter[ 3 ],
								 uint64_t &work, bool &visible ) {
	const bespinRankTrace_t &trace = *static_cast<const bespinRankTrace_t *>( context );
	double					 start[ 3 ];
	double					 end[ 3 ];
	for ( int axis = 0; axis < 3; ++axis ) {
		start[ axis ] = double( receiver.position[ axis ] ) + 0.5 * receiver.normal[ axis ];
		end[ axis ]	  = emitter[ axis ];
	}
	worldTriangleHit_t hit;
	if ( !trace.triangles.Trace( start, end, receiver.sourceSurface, trace.limits, work, hit ) ) {
		return false;
	}
	visible = hit.surface < 0;
	return true;
}

static bool CheckBespinRanking( const bspView_t &bsp, const retainedLightSet_t &lights,
								const idList<bespinReceiver_t> &receivers, const bespinLightRecipe_t &recipe,
								geometrySettings_t geometry, uint64_t &work, bespinLightLayout_t &groups,
								bespinLayoutDiagnostic_t &diagnostic ) {
	idList<bool> opaque;
	opaque.SetNum( bsp.RecordCount( LUMP_SHADERS ) );
	for ( int i = 0; i < opaque.Num( ); ++i ) {
		bspShader_t shader;
		if ( !bsp.ReadShader( i, shader ) ) {
			return false;
		}
		opaque[ i ] = ( shader.contents & raven::CONTENTS_OPAQUE ) != 0 &&
					  ( shader.contents & ( raven::CONTENTS_FOG | raven::CONTENTS_TRANSLUCENT ) ) == 0 &&
					  ( shader.surfaceFlags & ( raven::SURF_SKY | raven::SURF_NODRAW ) ) == 0;
	}
	const uint64_t held =
		uint64_t( receivers.NumAllocated( ) ) * sizeof( bespinReceiver_t ) + opaque.NumAllocated( ) * sizeof( bool );
	if ( held + bsp.FileBytes( ) >= geometry.limits.memoryLimit ) {
		return false;
	}
	geometry.limits.memoryLimit -= size_t( held );
	worldTriangleTrace_t triangles;
	if ( !triangles.Build( bsp, opaque.Ptr( ), opaque.Num( ), geometry, work ) ||
		 uint64_t( bsp.FileBytes( ) ) + triangles.MemoryBytes( ) >= geometry.limits.memoryLimit ) {
		return false;
	}
	geometry.limits.memoryLimit -= size_t( bsp.FileBytes( ) + triangles.MemoryBytes( ) );
	{
		idList<bool> visibility;
		if ( recipe.groupDistance > 0 && !BuildBespinPairVisibility( bsp, lights, recipe.groupDistance, triangles,
																	 geometry.limits, work, visibility ) ) {
			return false;
		}
		bspSettings_t groupLimits = geometry.limits;
		const size_t  maskBytes	  = size_t( visibility.NumAllocated( ) ) * sizeof( bool );
		if ( maskBytes >= groupLimits.memoryLimit ) {
			return false;
		}
		groupLimits.memoryLimit -= maskBytes;
		if ( !BuildBespinLightGroups( lights, recipe.groupDistance, visibility.Ptr( ), visibility.Num( ), groupLimits,
									  work, groups, diagnostic ) ) {
			return false;
		}
	}
	common->Printf(
		"jkxQ3Convert: grouped %d Bespin source lights into %d candidates (opaque brush and triangle visibility)\n",
		groups.sources.Num( ), groups.lights.Num( ) );
	const uint64_t groupBytes = uint64_t( groups.lights.NumAllocated( ) ) * sizeof( bespinLayoutLight_t ) +
								uint64_t( groups.sources.NumAllocated( ) ) * sizeof( int );
	if ( groupBytes >= geometry.limits.memoryLimit ) {
		return false;
	}
	geometry.limits.memoryLimit -= size_t( groupBytes );
	bespinRankTrace_t	trace = { triangles, geometry.limits };
	bespinLightScores_t scores;
	if ( !RankBespinDirectLights( lights, receivers, recipe, TraceBespinReceiver, &trace, geometry.limits, work, groups,
								  scores, diagnostic ) ) {
		return false;
	}
	const uint64_t scoreBytes =
		uint64_t( scores.reference.NumAllocated( ) + scores.contributions.NumAllocated( ) ) * sizeof( float );
	if ( scoreBytes >= geometry.limits.memoryLimit ) {
		return false;
	}
	geometry.limits.memoryLimit -= size_t( scoreBytes );
	bespinShapingReport_t shaped;
	if ( !ShapeBespinDirectLights( receivers, scores, recipe.coverage, geometry.limits, work, groups, shaped,
								   diagnostic ) ) {
		return false;
	}
	common->Printf( "jkxQ3Convert: shaped %d Bespin direct lights (original %.6f, selected %.6f, predicted %.6f)\n",
					shaped.shaped, shaped.originalContribution, shaped.selectedContribution,
					shaped.predictedContribution );
	int direct	   = 0;
	int keys	   = 0;
	int shadowless = 0;
	for ( int i = 0; i < groups.lights.Num( ); ++i ) {
		const bespinLayoutLight_t &light = groups.lights[ i ];
		if ( light.direct ) {
			++direct;
			keys += light.key ? 1 : 0;
			shadowless += light.shadows ? 0 : 1;
		}
	}
	common->Printf( "jkxQ3Convert: ranked Bespin layout (%d direct, %d keys, %d shadowless, %d opaque triangles)\n",
					direct, keys, shadowless, triangles.TriangleCount( ) );
	return true;
}

static void CheckBespinLightLayout( const char *profilePath, const bspView_t &bsp, const idList<unsigned char> &source,
									bspSettings_t limits, const char *inputStem, const char *outputStem,
									bool recipeOnly, int receiverCount ) {
	const char retailHash[] = "8215efa398336f6413ef9708a46cacac974bff15a65a031fee9ebb87290f7060";
	char	   hash[ 65 ];
	HashSourceBytes( source, hash );
	if ( strcmp( hash, retailHash ) != 0 ) {
		common->Warning( "jkxQ3Convert: light-layout-check requires the retail JK2 ffa_bespin BSP" );
		return;
	}
	entityView_t	   entities;
	retainedLightSet_t lights;
	if ( !entities.Open( bsp ) || !lights.Open( entities, source.Num( ) ) || lights.Count( ) != 370 ) {
		common->Warning( "jkxQ3Convert: light-layout-check expected 370 retained retail lights" );
		return;
	}
	idFileLocal	   file( fileSystem->OpenExplicitFileRead( profilePath ) );
	const int	   length	 = static_cast<idFile *>( file ) != NULL ? file->Length( ) : 0;
	const uint64_t heldBytes = uint64_t( source.Num( ) ) + uint64_t( length > 0 ? length : 0 );
	if ( length <= 0 || length > 2 * 1024 * 1024 || heldBytes >= limits.memoryLimit ) {
		common->Warning( "jkxQ3Convert: light-layout-check profile is missing or exceeds its memory budget" );
		return;
	}
	idList<char> profile;
	profile.SetNum( length );
	if ( file->Read( profile.Ptr( ), length ) != length ) {
		common->Warning( "jkxQ3Convert: light-layout-check could not read the profile" );
		return;
	}
	limits.memoryLimit -= size_t( heldBytes );
	bespinLayoutDiagnostic_t diagnostic;
	if ( recipeOnly ) {
		bespinLightRecipe_t recipe;
		if ( !ReadBespinLightRecipe( profile.Ptr( ), length, hash, lights, limits, recipe, diagnostic ) ) {
			common->Warning( "jkxQ3Convert: light-layout-recipe-check rejected recipe (error %d, line %d)",
							 int( diagnostic.error ), diagnostic.line );
			return;
		}
		common->Printf( "jkxQ3Convert: validated Bespin recipe (group %g, budget %d, coverage %.3f, shadowless %.3f)\n",
						double( recipe.groupDistance ), recipe.maxDirect, double( recipe.coverage ),
						double( recipe.shadowless ) );
		if ( receiverCount > 0 ) {
			geometrySettings_t geometry;
			geometry.limits = limits;
			// The sampler accounts for the BSP itself, while the recipe text remains live.
			geometry.limits.memoryLimit += source.Num( );
			uint64_t				 work = geometry.limits.maximumReferences;
			idList<bespinReceiver_t> receivers;
			geometryDiagnostic_t	 sampled;
			if ( !SampleBespinReceivers( bsp, NULL, 0, receiverCount, geometry, work, receivers, sampled ) ) {
				common->Warning( "jkxQ3Convert: Bespin receiver sampling failed (error %d, surface %d)",
								 int( sampled.error ), sampled.sourceIndex );
				return;
			}
			common->Printf( "jkxQ3Convert: sampled %d Bespin receivers (%llu references)\n", receivers.Num( ),
							static_cast<unsigned long long>( sampled.referencesProcessed ) );
			bespinLightLayout_t groups;
			if ( !CheckBespinRanking( bsp, lights, receivers, recipe, geometry, work, groups, diagnostic ) ) {
				common->Warning( "jkxQ3Convert: Bespin layout analysis failed or exhausted its budget (error %d)",
								 int( diagnostic.error ) );
				return;
			}
			if ( inputStem != NULL &&
				 !PublishBespinLightLayout( inputStem, outputStem, hash, lights, groups, limits ) ) {
				common->Warning(
					"jkxQ3Convert: recipe refresh requires a matching bake-only baseline and unused output stem" );
			}
		}
		return;
	}
	bespinLightLayout_t layout;
	if ( !ReadBespinLightLayout( profile.Ptr( ), length, hash, lights, limits, layout, diagnostic ) ) {
		common->Warning( "jkxQ3Convert: light-layout-check rejected profile (error %d, line %d)",
						 int( diagnostic.error ), diagnostic.line );
		return;
	}
	int direct = 0;
	for ( int i = 0; i < layout.lights.Num( ); ++i ) {
		direct += layout.lights[ i ].direct ? 1 : 0;
	}
	common->Printf( "jkxQ3Convert: validated Bespin light layout (%d rows, %d direct lights, %d source IDs)\n",
					layout.lights.Num( ), direct, layout.sources.Num( ) );
	if ( inputStem != NULL && !PublishBespinLightLayout( inputStem, outputStem, hash, lights, layout, limits ) ) {
		common->Warning(
			"jkxQ3Convert: light-layout-refresh requires a matching bake-only baseline and unused output stem" );
	}
}

static bool ReadVerifiedStaticOccluderMap( const idStr &inputBase, const bspSettings_t &limits, idMapFile &nativeMap ) {
	idStr alternate = inputBase;
	alternate.SetFileExtension( MD5R_PROC_FILE_EXT );
	const idStr classic = inputBase + ".proc";
	if ( GridPathExists( alternate ) || GridPathExists( alternate + Lexer::sCompiledFileSuffix ) ||
		 GridPathExists( classic + Lexer::sCompiledFileSuffix ) ||
		 GridPathExists( inputBase + ".map" + Lexer::sCompiledFileSuffix ) || GridPathExists( inputBase + ".ent" ) ||
		 GridPathExists( inputBase + ".entx" ) ) {
		common->Warning( "jkxQ3Convert: static model trimming requires a text MAP and classic PROC without overrides" );
		return false;
	}
	if ( !nativeMap.Parse( inputBase, true, false, false ) ) {
		return false;
	}
	{
		idFileLocal			 file( fileSystem->OpenFileRead( classic, false ) );
		procAreaView_t		 ownership;
		procAreaDiagnostic_t diagnostic;
		if ( static_cast<idFile *>( file ) == NULL ||
			 !ReadProcAreas( *file, nativeMap.GetGeometryCRC( ), limits, ownership, diagnostic ) ) {
			common->Warning( "jkxQ3Convert: static model trimming requires a matching compiled PROC (error %d)",
							 int( diagnostic.error ) );
			return false;
		}
	}
	return true;
}

static bool CollectRetainedStaticTrace( const idStr &inputBase, const bspSettings_t &limits, uint64_t &work,
										idList<staticOccluderTriangle_t> &native, uint64_t &modelBytes ) {
	idMapFile nativeMap;
	return ReadVerifiedStaticOccluderMap( inputBase, limits, nativeMap ) &&
		   CollectNativeStaticOccluders( nativeMap, limits, work, native, modelBytes );
}

static bool ReadSceneStaticOccluders( const char *reference, const idList<unsigned char> &source, idMapFile &nativeMap,
									  uint64_t &mapBytes ) {
	if ( !idGameDirPolicy::IsPortableSegment( reference ) || strchr( reference, '.' ) != NULL ||
		 strlen( reference ) > 100 ) {
		common->Warning( "jkxQ3Convert: static occluder reference must be a portable map stem" );
		return false;
	}
	const idStr inputBase = outputNamespace.Map( reference );
	char		hash[ 65 ];
	HashSourceBytes( source, hash );
	const idStr header = va( "{\n\"version\":1,\n\"stringEncoding\":\"source-bytes-as-U+0000-U+00FF\",\n"
							 "\"sourceBspSha256\":\"%s\",",
							 hash );
	{
		idFileLocal provenance( fileSystem->OpenFileRead( inputBase + ".entities.json", false ) );
		char		prefix[ 256 ];
		if ( static_cast<idFile *>( provenance ) == NULL ||
			 provenance->Read( prefix, header.Length( ) ) != header.Length( ) ||
			 memcmp( prefix, header.c_str( ), header.Length( ) ) != 0 ) {
			common->Warning( "jkxQ3Convert: static occluder reference BSP does not match map provenance" );
			return false;
		}
	}
	bspSettings_t limits;
	const int	  length = fileSystem->ReadFile( inputBase + ".map", NULL );
	if ( length <= 0 || length > 64 * 1024 * 1024 ) {
		common->Warning( "jkxQ3Convert: static occluder reference map is missing or exceeds its size limit" );
		return false;
	}
	mapBytes			= uint64_t( length ) * 3;
	const uint64_t held = uint64_t( source.Num( ) ) + mapBytes;
	if ( held >= limits.memoryLimit ) {
		return false;
	}
	limits.memoryLimit -= size_t( held );
	return ReadVerifiedStaticOccluderMap( inputBase, limits, nativeMap );
}

static bool ClassifyRetainedWorld( const char *base, const bspView_t &bsp, const bspSettings_t &budget, uint64_t &work,
								   idList<bool> &opaque ) {
	bspModel_t		   model;
	const int		   count = bsp.RecordCount( LUMP_SHADERS );
	const uint64_t	   held	 = uint64_t( bsp.FileBytes( ) ) + uint64_t( count ) * 2 * sizeof( bool ) + 4096;
	if ( !bsp.ReadModel( 0, model ) || held >= budget.memoryLimit ||
		 uint64_t( model.surfaceCount ) + uint64_t( count ) > work ) {
		return false;
	}
	work -= uint64_t( model.surfaceCount ) + uint64_t( count );
	opaque.SetNum( count );
	for ( int i = 0; i < count; ++i ) {
		opaque[ i ] = false;
	}
	{
		bspSettings_t limits = budget;
		limits.memoryLimit -= size_t( held );
		limits.maximumReferences = work;
		assetSet_t assets;
		if ( !OpenSources( base, assets, limits ) ) {
			return false;
		}
		librarySettings_t librarySettings;
		librarySettings.shaders.limits = limits;
		shaderLibrary_t library;
		if ( !library.Open( assets, librarySettings ) || library.Diagnostic( ).references > work ) {
			return false;
		}
		work -= library.Diagnostic( ).references;
		const uint64_t libraryBytes = assets.MemoryBytes( ) + library.MemoryBytes( );
		if ( libraryBytes >= limits.memoryLimit ) {
			return false;
		}
		materialSettings_t material;
		material.limits = limits;
		material.limits.memoryLimit -= size_t( libraryBytes );
		idList<bool> classified;
		classified.SetNum( count );
		for ( int i = 0; i < count; ++i ) {
			classified[ i ] = false;
		}
		for ( int i = 0; i < model.surfaceCount; ++i ) {
			bspSurface_t surface;
			if ( ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ||
				 !bsp.ReadSurface( model.firstSurface + i, surface ) || surface.shader < 0 ||
				 surface.shader >= count ) {
				return false;
			}
			if ( surface.type == MST_FLARE || ( surface.type != MST_PATCH && surface.indexCount == 0 ) ||
				 classified[ surface.shader ] ) {
				continue;
			}
			bspShader_t shader;
			if ( !bsp.ReadShader( surface.shader, shader ) ||
				 !ClassifyTriangleOccluder( shader, library, material, work, opaque[ surface.shader ] ) ) {
				return false;
			}
			classified[ surface.shader ] = true;
		}
	}
	return true;
}

static bool BuildRetainedLightTrace( const idStr &inputBase, const bspView_t &bsp, mapSettings_t &settings,
									 bool includeStatic, const char *retailBase, worldTriangleTrace_t &trace ) {
	geometrySettings_t geometry = settings.geometry;
	uint64_t		   work		= geometry.limits.maximumReferences;
	idList<bool>	   opaque;
	if ( retailBase != NULL && !ClassifyRetainedWorld( retailBase, bsp, geometry.limits, work, opaque ) ) {
		return false;
	}
	const uint64_t opacityBytes = uint64_t( opaque.NumAllocated( ) ) * sizeof( bool );
	if ( opacityBytes >= geometry.limits.memoryLimit ) {
		return false;
	}
	geometry.limits.memoryLimit -= size_t( opacityBytes );
	uint64_t						 modelBytes = 0;
	idList<staticOccluderTriangle_t> native;
	if ( includeStatic && !CollectRetainedStaticTrace( inputBase, geometry.limits, work, native, modelBytes ) ) {
		return false;
	}
	const uint64_t nativeBytes = modelBytes + uint64_t( native.NumAllocated( ) ) * sizeof( staticOccluderTriangle_t );
	if ( nativeBytes >= geometry.limits.memoryLimit ) {
		return false;
	}
	geometry.limits.memoryLimit -= size_t( nativeBytes );
	if ( !trace.Build( bsp, opaque.Ptr( ), opaque.Num( ), geometry, work, includeStatic ? &native : NULL ) ||
		 modelBytes + trace.MemoryBytes( ) >= settings.geometry.limits.memoryLimit ) {
		return false;
	}
	settings.geometry.limits.memoryLimit -= size_t( modelBytes + trace.MemoryBytes( ) );
	settings.geometry.limits.maximumReferences = work;
	settings.worldTriangles					   = &trace;
	const char *scope = retailBase == NULL ? "native static" : ( includeStatic ? "world and native static" : "world" );
	common->Printf( "jkxQ3Convert: retained light occlusion indexed %d opaque %s triangles\n", trace.TriangleCount( ),
					scope );
	return true;
}

static void MakeLightOverlapVariant( const idCmdArgs &args ) {
	const char *inputStem  = args.Argv( 2 );
	const char *outputStem = args.Argv( 3 );
	const char *countText  = args.Argv( 4 );
	char	   *end		   = NULL;
	const long	count	   = strtol( countText, &end, 10 );
	const char *shadowMode = args.Argv( 5 );
	const char *fraction   = args.Argv( 6 );
	const char *radius	   = NULL;
	if ( idStr::Cmp( fraction, "1" ) == 0 ) {
		radius = "1024";
	} else if ( idStr::Cmp( fraction, "1/3" ) == 0 ) {
		radius = "341.333333";
	} else if ( idStr::Cmp( fraction, "1/2" ) == 0 ) {
		radius = "512";
	} else if ( idStr::Cmp( fraction, "2/3" ) == 0 ) {
		radius = "682.666667";
	}
	if ( !idGameDirPolicy::IsPortableSegment( inputStem ) || !idGameDirPolicy::IsPortableSegment( outputStem ) ||
		 strchr( inputStem, '.' ) != NULL || strchr( outputStem, '.' ) != NULL || strlen( inputStem ) > 100 ||
		 strlen( outputStem ) > 100 || idStr::Icmp( inputStem, outputStem ) == 0 || countText == end || *end != '\0' ||
		 count < 0 || count > 25 || radius == NULL ||
		 ( idStr::Cmp( shadowMode, "on" ) != 0 && idStr::Cmp( shadowMode, "off" ) != 0 ) ) {
		common->Warning( "jkxQ3Convert: invalid light-overlap variant settings" );
		return;
	}
	const idStr input	   = outputNamespace.Map( inputStem ) + ".map";
	const idStr output	   = outputNamespace.Map( outputStem ) + ".map";
	const int	inputBytes = fileSystem->ReadFile( input, NULL );
	if ( inputBytes <= 0 || inputBytes > 32 * 1024 * 1024 || GridPathExists( output ) ||
		 GridPathExists( output + ".pending" ) ) {
		common->Warning( "jkxQ3Convert: light-overlap input missing or too large, or output already exists" );
		return;
	}
	idMapFile map;
	if ( GridPathExists( input + Lexer::sCompiledFileSuffix ) || !map.Parse( input, true, false, false ) ||
		 map.GetNumEntities( ) == 0 ||
		 idStr::Icmp( map.GetEntity( 0 )->epairs.GetString( "classname" ), "worldspawn" ) != 0 ) {
		common->Warning( "jkxQ3Convert: light-overlap requires a native text MAP with worldspawn" );
		return;
	}
	map.RemoveEntities( "light" );
	map.RemoveEntities( "info_player_start" );
	idDict	   &world			= map.GetEntity( 0 )->epairs;
	const idStr spawnOrigin		= world.GetString( "q3_overlap_spawn_origin" );
	const idStr spawnYaw		= world.GetString( "q3_overlap_spawn_yaw" );
	const idStr emitterOrigin	= world.GetString( "q3_overlap_light_origin" );
	const idStr emitterMaterial = world.GetString( "q3_overlap_light_material" );
	if ( spawnOrigin.IsEmpty( ) || spawnYaw.IsEmpty( ) || emitterOrigin.IsEmpty( ) || emitterMaterial.IsEmpty( ) ) {
		common->Warning(
			"jkxQ3Convert: light-overlap requires spawn origin, yaw, light origin and material in worldspawn" );
		return;
	}
	world.Delete( "q3_overlap_spawn_origin" );
	world.Delete( "q3_overlap_spawn_yaw" );
	world.Delete( "q3_overlap_light_origin" );
	world.Delete( "q3_overlap_light_material" );
	for ( int i = 1; i < map.GetNumEntities( ); ++i ) {
		idDict	   &epairs	  = map.GetEntity( i )->epairs;
		const char *classname = epairs.GetString( "classname" );
		if ( idStr::Icmp( classname, "func_door" ) == 0 || idStr::Icmp( classname, "func_mover" ) == 0 ) {
			epairs.Set( "classname", "func_static" );
		}
		if ( idStr::Icmpn( epairs.GetString( "name" ), "overlap_", 12 ) == 0 ) {
			common->Warning( "jkxQ3Convert: light-overlap input already uses reserved entity names" );
			return;
		}
	}
	idMapEntity *spawn = new idMapEntity;
	spawn->epairs.Set( "classname", "info_player_start" );
	spawn->epairs.Set( "origin", spawnOrigin );
	spawn->epairs.Set( "angle", spawnYaw );
	map.AddEntity( spawn );
	for ( int i = 0; i < count; ++i ) {
		idMapEntity *light = new idMapEntity;
		light->epairs.Set( "classname", "light" );
		light->epairs.Set( "name", va( "overlap_%d", i ) );
		light->epairs.Set( "origin", emitterOrigin );
		light->epairs.Set( "light_radius", va( "%s %s %s", radius, radius, radius ) );
		light->epairs.Set( "_color", "0.04 0.04 0.04" );
		light->epairs.Set( "texture", emitterMaterial );
		light->epairs.SetBool( "noshadows", idStr::Cmp( shadowMode, "off" ) == 0 );
		light->epairs.Set( "overlap_test", "1" );
		map.AddEntity( light );
	}
	idFile_Memory contents;
	contents.Printf( "Version %d\n", CURRENT_MAP_VERSION );
	for ( int i = 0; i < map.GetNumEntities( ); ++i ) {
		if ( !map.GetEntity( i )->Write( &contents, i ) ) {
			common->Warning( "jkxQ3Convert: light-overlap could not serialize entity %d", i );
			return;
		}
	}
	if ( !PublishGeneratedFile( output, contents.GetDataPtr( ), contents.Length( ) ) ) {
		common->Warning( "jkxQ3Convert: light-overlap could not write %s", output.c_str( ) );
		return;
	}
	common->Printf( "jkxQ3Convert: light-overlap wrote %s (%ld lights, shadows %s, radius %s)\n", output.c_str( ),
					count, shadowMode, radius );
}

struct fixtureReplacement_t {
	int	  sourceEntity	= -1;
	int	  fixtureEntity = -1;
	idStr text;
};

static void AppendFixtureVector( idStr &text, const char *key, const float value[ 3 ] ) {
	text.Append(
		va( "\"%s\" \"%.9g %.9g %.9g\"\n", key, double( value[ 0 ] ), double( value[ 1 ] ), double( value[ 2 ] ) ) );
}

static bool SpliceFixtureLights( const idList<char> &original, const idList<fixtureReplacement_t> &replacements,
								 const idList<int> &removals, int &removedCount, idFile_Memory &result,
								 const bspSettings_t &limits ) {
	removedCount = 0;
	Lexer lexer( LEXFL_NOFATALERRORS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS );
	lexer.LoadMemory( original.Ptr( ), original.Num( ), "fixture refresh" );
	idToken token;
	if ( !lexer.ExpectTokenString( "Version" ) || !lexer.ExpectTokenString( "3" ) ) {
		return false;
	}
	idList<bool> found;
	found.SetNum( replacements.Num( ) );
	for ( int i = 0; i < found.Num( ); ++i ) {
		found[ i ] = false;
	}
	int		 cursor = 0;
	uint64_t work	= limits.maximumReferences;
	while ( lexer.ReadToken( &token ) ) {
		const int begin = lexer.GetLastWhiteSpaceEnd( );
		if ( token != "{" ) {
			return false;
		}
		int	   depth = 1;
		idStr  name;
		idStr  classname;
		idStr  parent;
		idDict fields;
		bool   fixtureHead = false;
		while ( depth > 0 ) {
			if ( work-- == 0 || ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ||
				 !lexer.ReadToken( &token ) ) {
				return false;
			}
			if ( token.type == TT_PUNCTUATION ) {
				depth += token == "{" ? 1 : token == "}" ? -1 : 0;
			} else if ( depth == 1 ) {
				idToken value;
				if ( token.type != TT_STRING || !lexer.ReadToken( &value ) || value.type != TT_STRING ) {
					return false;
				}
				fields.Set( token, value );
				if ( token == "parent_light" ) {
					parent = value;
				}
				if ( token == "name" ) {
					name = value;
				} else if ( token == "classname" ) {
					classname = value;
				} else if ( token == "q3_model_fixture" ) {
					fixtureHead = true;
				}
			}
		}
		bool removed = false;
		for ( int i = 0; i < removals.Num( ); ++i ) {
			if ( name != va( "q3_light_%d", removals[ i ] ) ) {
				continue;
			}
			if ( classname != "light" || fields.GetInt( "q3_source_entity", "-1" ) != removals[ i ] ||
				 result.Write( original.Ptr( ) + cursor, begin - cursor ) != begin - cursor ) {
				return false;
			}
			cursor = lexer.GetFileOffset( );
			++removedCount;
			removed = true;
			break;
		}
		if ( removed ) {
			continue;
		}
		bool replaced = false;
		for ( int i = 0; i < replacements.Num( ); ++i ) {
			const fixtureReplacement_t &replacement = replacements[ i ];
			const idStr					primary		= va( "q3_light_%d", replacement.sourceEntity );
			if ( name == primary || ( fixtureHead && name == primary + "_head1" ) ) {
				if ( classname != "light" ||
					 result.Write( original.Ptr( ) + cursor, begin - cursor ) != begin - cursor ) {
					return false;
				}
				if ( name == primary ) {
					if ( found[ i ] || result.Write( replacement.text.c_str( ), replacement.text.Length( ) ) !=
										   replacement.text.Length( ) ) {
						return false;
					}
					found[ i ] = true;
				}
				cursor	 = lexer.GetFileOffset( );
				replaced = true;
				break;
			}
		}
		if ( replaced ) {
			continue;
		}
		// A selected child must be replaced before releasing any parent's other children.
		for ( int i = 0; i < replacements.Num( ) + removals.Num( ); ++i ) {
			const int parentEntity =
				i < replacements.Num( ) ? replacements[ i ].sourceEntity : removals[ i - replacements.Num( ) ];
			const idStr primary = va( "q3_light_%d", parentEntity );
			if ( classname == "light" && parent == primary ) {
				// A projector is no longer an omni parent for its former children.
				fields.Delete( "light_group" );
				fields.Delete( "parent_light" );
				fields.Delete( "q3_parent_overlap" );
				if ( idStr::FindText( fields.GetString( "texture" ), "/sublight_fit" ) >= 0 ) {
					fields.Delete( "texture" );
				}
				idStr restored = "{\n";
				for ( int field = 0; field < fields.GetNumKeyVals( ); ++field ) {
					const idKeyValue &pair = *fields.GetKeyVal( field );
					restored.Append( va( "\"%s\" \"%s\"\n", pair.GetKey( ).c_str( ), pair.GetValue( ).c_str( ) ) );
				}
				restored.Append( "}\n" );
				if ( result.Write( original.Ptr( ) + cursor, begin - cursor ) != begin - cursor ||
					 result.Write( restored.c_str( ), restored.Length( ) ) != restored.Length( ) ) {
					return false;
				}
				cursor = lexer.GetFileOffset( );
				break;
			}
		}
	}
	for ( int i = 0; i < found.Num( ); ++i ) {
		if ( !found[ i ] ) {
			common->Warning( "jkxQ3Convert: fixture source light %d absent from native map",
							 replacements[ i ].sourceEntity );
			return false;
		}
	}
	return !lexer.HadError( ) &&
		   result.Write( original.Ptr( ) + cursor, original.Num( ) - cursor ) == original.Num( ) - cursor;
}

static bool ExportFixtureRamp( const idStr &path, const modelLightSettings_t &profile, const lightProjector_t &spot,
							   bool depth, const surfaceMesh_t *lensMesh, const fixtureLens_t *lens,
							   const idList<byte> &mask, int maskWidth, int maskHeight, float maskPeak,
							   const bspSettings_t &limits, uint64_t &work ) {
	const int	 width	= depth ? 1024 : 256;
	const int	 height = depth ? 1 : 256;
	idList<byte> image;
	image.SetNum( 18 + width * height * 3 );
	memset( image.Ptr( ), 0, image.Num( ) );
	image[ 2 ]	= 2;
	image[ 12 ] = byte( width & 255 );
	image[ 13 ] = byte( width >> 8 );
	image[ 14 ] = byte( height & 255 );
	image[ 15 ] = byte( height >> 8 );
	image[ 16 ] = 24;
	image[ 17 ] = 32;
	for ( int y = 0; y < height; ++y ) {
		if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
			return false;
		}
		for ( int x = 0; x < width; ++x ) {
			const float u = ( x + 0.5f ) / width;
			const float v = ( y + 0.5f ) / height;
			float		value;
			if ( depth ) {
				const float distance  = spot.nearDepth + u * ( spot.farDepth - spot.nearDepth );
				const float remaining = Max( 0.0f, 1.0f - distance / profile.range );
				value				  = remaining * remaining;
			} else {
				const float sx		  = 2 * u - 1;
				const float sy		  = 2 * v - 1;
				const float remaining = profile.rectangularMask
											? Max( 0.0f, 1.0f - sx * sx ) * Max( 0.0f, 1.0f - sy * sy )
											: Max( 0.0f, 1.0f - sx * sx - sy * sy );
				value				  = remaining * remaining;
				float		   uv[ 2 ];
				const uint64_t cost = lensMesh != NULL ? uint64_t( lensMesh->indices.Num( ) ) + 4 : 4;
				if ( work < cost || lensMesh == NULL || lens == NULL || maskWidth <= 0 || maskHeight <= 0 ||
					 maskPeak <= 0 ) {
					return false;
				}
				work -= cost;
				if ( !FixtureLensUv( *lensMesh, *lens, spot, u, v, uv ) ) {
					value = 0;
				} else {
					if ( profile.repeatMask ) {
						uv[ 0 ] -= floorf( uv[ 0 ] );
						uv[ 1 ] -= floorf( uv[ 1 ] );
					}
					const float px = idMath::ClampFloat( 0, float( maskWidth - 1 ), uv[ 0 ] * maskWidth - .5f );
					const float py = idMath::ClampFloat( 0, float( maskHeight - 1 ), uv[ 1 ] * maskHeight - .5f );
					const int	ix = int( px );
					const int	iy = int( py );
					float		brightness = 0;
					for ( int row = 0; row < 2; ++row ) {
						for ( int col = 0; col < 2; ++col ) {
							const int offset =
								4 * ( Min( iy + row, maskHeight - 1 ) * maskWidth + Min( ix + col, maskWidth - 1 ) );
							const float weight =
								( col == 0 ? 1 - ( px - ix ) : px - ix ) * ( row == 0 ? 1 - ( py - iy ) : py - iy );
							const float luminance =
								.2126f * mask[ offset ] + .7152f * mask[ offset + 1 ] + .0722f * mask[ offset + 2 ];
							brightness += weight * luminance / maskPeak;
						}
					}
					value *= powf( idMath::ClampFloat( 0, 1, brightness ), profile.maskContrast );
				}
			}
			if ( x == 0 || x == width - 1 || ( !depth && ( y == 0 || y == height - 1 ) ) ) {
				value = 0;
			}
			const int pixel = 18 + ( y * width + x ) * 3;
			image[ pixel ] = image[ pixel + 1 ] = image[ pixel + 2 ] = byte( value * 255 + 0.5f );
		}
	}
	return PublishGeneratedFile( path, image.Ptr( ), image.Num( ) );
}

static bool AppendSurfaceFixtureLights( const bspView_t &bsp, retainedLightSet_t &lights, assetSet_t &assets,
										const procAreaView_t &areas, const char *outputStem,
										const bspSettings_t &limits, uint64_t &work,
										idList<fixtureReplacement_t> &replacements, idStrList &owned, idStr &materials,
										idStr &report, int &heads ) {
	bspModel_t world;
	if ( !bsp.ReadModel( 0, world ) ) {
		return false;
	}
	for ( int si = world.firstSurface; si < world.firstSurface + world.surfaceCount; ++si ) {
		if ( work == 0 || ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ) {
			return false;
		}
		--work;
		bspSurface_t surface;
		bspShader_t	 shader;
		if ( !bsp.ReadSurface( si, surface ) || !bsp.ReadShader( surface.shader, shader ) ) {
			return false;
		}
		const modelLightSettings_t *profile = FindSurfaceFixtureSettings( shader.name );
		if ( profile == NULL || surface.type != MST_PLANAR ) {
			continue;
		}
		surfaceMesh_t	   mesh;
		geometrySettings_t geometry;
		geometry.limits = limits;
		geometryDiagnostic_t diagnostic;
		if ( !DecodeSurface( bsp, si, geometry, mesh, diagnostic ) ) {
			return false;
		}
		idVec3 center = vec3_origin;
		idVec3 normal = vec3_origin;
		if ( mesh.vertices.Num( ) == 0 ) {
			continue;
		}
		for ( int v = 0; v < mesh.vertices.Num( ); ++v ) {
			const meshVertex_t &vertex = mesh.vertices[ v ];
			center += idVec3( vertex.xyz[ 0 ], vertex.xyz[ 1 ], vertex.xyz[ 2 ] ) / mesh.vertices.Num( );
			normal += idVec3( vertex.normal[ 0 ], vertex.normal[ 1 ], vertex.normal[ 2 ] );
		}
		if ( normal.Normalize( ) < .001f ) {
			continue;
		}
		const retainedLight_t *source = NULL;
		float				   best	  = profile->associationDistance;
		float				   second = best;
		for ( int l = 0; l < lights.Count( ); ++l ) {
			if ( work == 0 ) {
				return false;
			}
			--work;
			const retainedLight_t &candidate = *lights.Light( l );
			if ( candidate.targetEntity < 0 || candidate.protectedSource || candidate.intensity <= 0 ) {
				continue;
			}
			const idVec3 delta = idVec3( candidate.origin[ 0 ], candidate.origin[ 1 ], candidate.origin[ 2 ] ) - center;
			const idVec3 direction( candidate.direction[ 0 ], candidate.direction[ 1 ], candidate.direction[ 2 ] );
			if ( delta * normal <= 0 || direction * normal < .707f ) {
				continue;
			}
			const float distance = delta.Length( );
			if ( distance < best ) {
				second = best;
				best   = distance;
				source = &candidate;
			} else if ( distance < second ) {
				second = distance;
			}
		}
		// The image is also used as decorative trim. It becomes a fixture only with
		// a uniquely associated authored spotlight, never by material alone.
		if ( source == NULL ) {
			continue;
		}
		if ( second <= best * 1.1f || replacements.Num( ) >= 256 ) {
			return false;
		}
		for ( int j = 0; j < replacements.Num( ); ++j ) {
			if ( replacements[ j ].sourceEntity == source->sourceEntity ) {
				return false;
			}
		}
		lightProjector_t spot = { };
		fixtureLens_t	 lens;
		if ( !BuildSurfaceFixtureProjector( mesh, *profile, limits, work, spot, lens ) ) {
			common->Warning( "jkxQ3Convert: rectangular fixture surface %d aperture is invalid", si );
			return false;
		}
		projectorTrim_t trim;
		bool			sides;
		if ( !TrimProjectorDepth( bsp, world, lightRaySettings_t( ), limits, work, spot, trim, NULL, si,
								  spot.nearDepth - profile->emitterClearance ) ||
			 !FitProjectorAreaSides( areas, limits, work, spot, sides, &bsp, &world, NULL, si, trim.trimmed ) ) {
			return false;
		}
		assetReference_t	  reference;
		idList<unsigned char> encoded;
		idList<byte>		  pixels;
		int					  width		 = 0;
		int					  height	 = 0;
		uint64_t			  peakMemory = 0;
		uint64_t			  imageWork	 = work;
		materialSettings_t	  imageSettings;
		imageSettings.limits = limits;
		if ( !assets.Image( profile->maskImage, reference ) ||
			 !ReadSourcePixels( assets, reference, limits.memoryLimit, encoded, pixels, width, height, work, peakMemory,
								imageWork, imageSettings ) ) {
			return false;
		}
		work	   = Min( work, imageWork );
		float peak = 0;
		for ( int pixel = 0; pixel < pixels.Num( ); pixel += 4 ) {
			peak = Max( peak, .2126f * pixels[ pixel ] + .7152f * pixels[ pixel + 1 ] + .0722f * pixels[ pixel + 2 ] );
		}
		if ( peak <= 0 ) {
			return false;
		}
		char hash[ 65 ];
		HashSourceBytes( encoded, hash );
		const idStr material =
			outputNamespace.Assets( "lights" ) + outputStem + va( "/fixture_%d_0", source->sourceEntity );
		const idStr zPath  = material + "_z.tga";
		const idStr xyPath = material + "_xy.tga";
		if ( !ExportFixtureRamp( zPath, *profile, spot, true, &mesh, &lens, pixels, width, height, peak, limits,
								 work ) ) {
			return false;
		}
		owned.Append( zPath );
		if ( !ExportFixtureRamp( xyPath, *profile, spot, false, &mesh, &lens, pixels, width, height, peak, limits,
								 work ) ) {
			return false;
		}
		owned.Append( xyPath );
		materials.Append( material + "\n{\nzeroclamp\nlightFalloffImage " + zPath + "\n{\nmap " + xyPath +
						  "\nzeroclamp\ncolored\n}\n}\n" );
		fixtureReplacement_t replacement;
		replacement.sourceEntity  = source->sourceEntity;
		replacement.fixtureEntity = -si - 1;
		replacement.text		  = va(
			"{\n\"classname\" \"light\"\n\"name\" \"q3_light_%d\"\n\"q3_source_entity\" \"%d\"\n\"q3_fixture_surface\" "
			"\"%d\"\n\"q3_light_style\" \"%d\"\n\"texture\" \"%s\"\n\"q3_light_protected\" \"1\"\n",
			source->sourceEntity, source->sourceEntity, si, source->style, material.c_str( ) );
		AppendFixtureVector( replacement.text, "origin", spot.origin );
		float color[ 3 ];
		for ( int a = 0; a < 3; ++a ) {
			color[ a ] = profile->color[ a ] * profile->intensity;
		}
		AppendFixtureVector( replacement.text, "_color", color );
		AppendFixtureVector( replacement.text, "light_target", spot.target );
		AppendFixtureVector( replacement.text, "light_right", spot.right );
		AppendFixtureVector( replacement.text, "light_up", spot.up );
		AppendFixtureVector( replacement.text, "light_start", spot.start );
		AppendFixtureVector( replacement.text, "light_end", spot.end );
		if ( source->startOff ) {
			replacement.text.Append( "\"start_off\" \"1\"\n" );
		}
		replacement.text.Append( "}\n" );
		if ( replacements.Num( ) != 0 ) {
			report.Append( "," );
		}
		report.Append( va( "\n{\"sourceSurface\":%d,\"sourceLight\":%d,\"heads\":1,\"profile\":\"%s\","
						   "\"halfAngleDegrees\":%.9g,\"intensityPerHead\":%.9g,\"attenuationRange\":%.9g,"
						   "\"maskImage\":\"%s\",\"maskSha256\":\"%s\",\"sourceIntensity\":%.9g}",
						   si, source->sourceEntity, shader.name, double( profile->halfAngleDegrees ),
						   double( profile->intensity ), double( profile->range ), profile->maskImage, hash,
						   double( source->intensity ) ) );
		replacements.Append( replacement );
		++heads;
	}
	return true;
}

static void RefreshFixtureLighting( const idCmdArgs &args, const bspView_t &bsp, const idList<unsigned char> &source ) {
	const char *inputStem  = args.Argv( 3 );
	const char *outputStem = args.Argv( 4 );
	if ( !idGameDirPolicy::IsPortableSegment( inputStem ) || !idGameDirPolicy::IsPortableSegment( outputStem ) ||
		 strchr( inputStem, '.' ) != NULL || strchr( outputStem, '.' ) != NULL ||
		 idStr::Icmp( inputStem, outputStem ) == 0 ) {
		common->Warning( "jkxQ3Convert: fixture-refresh requires distinct portable stems" );
		return;
	}
	bspSettings_t limits;
	limits.maximumReferences = DENSE_LIGHT_TRACE_REFERENCE_LIMIT;
	entityView_t	   entities;
	retainedLightSet_t lights;
	assetSet_t		   assets;
	idMapFile		   native;
	const idStr		   input  = outputNamespace.Map( inputStem );
	const idStr		   output = outputNamespace.Map( outputStem );
	char			   hash[ 65 ];
	HashSourceBytes( source, hash );
	const idStr	 expected = va( "\"sourceBspSha256\":\"%s\"", hash );
	idList<char> provenance;
	idList<char> original;
	const idStr	 paths[ 2 ] = { input + ".entities.json", input + ".map" };
	for ( int i = 0; i < 2; ++i ) {
		idFileLocal	  file( fileSystem->OpenFileRead( paths[ i ], false ) );
		idList<char> &data = i == 0 ? provenance : original;
		if ( static_cast<idFile *>( file ) == NULL || file->Length( ) <= 0 || file->Length( ) > 64 * 1024 * 1024 ) {
			common->Warning( "jkxQ3Convert: fixture-refresh input missing or oversized" );
			return;
		}
		data.SetNum( file->Length( ) + 1 );
		if ( file->Read( data.Ptr( ), data.Num( ) - 1 ) != data.Num( ) - 1 ) {
			return;
		}
		data[ data.Num( ) - 1 ] = 0;
	}
	if ( strstr( provenance.Ptr( ), expected.c_str( ) ) == NULL || GridPathExists( output + ".map" ) ||
		 !RefreshCompanionSlotsAvailable( output ) || !entities.Open( bsp ) ||
		 !lights.Open( entities, source.Num( ) ) || !OpenSources( args.Argv( 5 ), assets, limits ) ||
		 !native.Parse( input, true, false, false ) ) {
		common->Warning( "jkxQ3Convert: fixture-refresh identity, assets or output validation failed" );
		return;
	}
	original.SetNum( original.Num( ) - 1 );
	const uint64_t held =
		uint64_t( original.Num( ) ) * 3 + source.Num( ) + entities.MemoryBytes( ) + assets.MemoryBytes( );
	if ( held >= limits.memoryLimit ) {
		return;
	}
	limits.memoryLimit -= size_t( held );
	uint64_t			 work = limits.maximumReferences;
	procAreaView_t		 areas;
	procAreaDiagnostic_t areaDiagnostic;
	idFileLocal			 proc( fileSystem->OpenFileRead( input + ".proc", false ) );
	if ( static_cast<idFile *>( proc ) == NULL ||
		 !ReadProcAreas( *proc, native.GetGeometryCRC( ), limits, areas, areaDiagnostic ) ) {
		common->Warning( "jkxQ3Convert: fixture-refresh requires matching native areas" );
		return;
	}
	idList<surfaceMesh_t>		cached;
	const modelLightSettings_t *cachedProfile = NULL;
	idList<byte>				maskPixels;
	int							maskWidth	   = 0;
	int							maskHeight	   = 0;
	float						maskPeak	   = 0;
	char						maskHash[ 65 ] = { };

	idList<fixtureReplacement_t> replacements;
	idStrList					 owned;
	idStr						 materials;
	idStr						 report =
		"{\n\"version\":2,\"attenuation\":\"model-profile quadratic depth and radial falloff\",\n\"fixtures\":[";
	bool success = true;
	int	 heads	 = 0;
	for ( int entity = 0; entity < entities.Count( ) && success; ++entity ) {
		if ( work == 0 || ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ) {
			success = false;
			break;
		}
		--work;
		const entityString_t *model = entities.Find( entity, "model" );
		if ( model == NULL ) {
			continue;
		}
		char modelName[ 1024 ];
		if ( !entities.CopyString( *model, modelName, sizeof( modelName ) ) ) {
			success = false;
			break;
		}
		const modelLightSettings_t *profile = FindModelLightSettings( modelName );
		if ( profile == NULL ) {
			continue;
		}
		if ( profile != cachedProfile ) {
			assetReference_t	  reference;
			idList<unsigned char> modelBytes;
			cached.Clear( );
			if ( !assets.Find( profile->sourceModel, reference ) ||
				 !assets.Read( reference, modelBytes, 1024 * 1024 ) ||
				 !ReadStaticMd3( modelBytes.Ptr( ), modelBytes.Num( ), limits, cached ) ) {
				success = false;
				break;
			}
			idList<unsigned char> encodedMask;
			materialSettings_t	  imageSettings;
			imageSettings.limits = limits;
			uint64_t peak		 = 0;
			uint64_t imageWork	 = work;
			if ( profile->maskImage == NULL || profile->maskContrast <= 0 ||
				 !assets.Image( profile->maskImage, reference ) ||
				 !ReadSourcePixels( assets, reference, limits.memoryLimit, encodedMask, maskPixels, maskWidth,
									maskHeight, work, peak, imageWork, imageSettings ) ) {
				success = false;
				break;
			}
			work = Min( work, imageWork );
			HashSourceBytes( encodedMask, maskHash );
			maskPeak = 0;
			for ( int pixel = 0; pixel < maskPixels.Num( ); pixel += 4 ) {
				maskPeak = Max( maskPeak, .2126f * maskPixels[ pixel ] + .7152f * maskPixels[ pixel + 1 ] +
											  .0722f * maskPixels[ pixel + 2 ] );
			}
			if ( maskPeak <= 0 ) {
				success = false;
				break;
			}
			cachedProfile = profile;
		}
		mapScriptRunner_t pose = { };
		bool			  found;
		if ( !SimplePlacedModel( entities, entity ) || !ReadPlacedModel( entities, entity, false, 0, pose ) ||
			 !entities.Vector( entity, "origin", pose.origin, found ) || !found ) {
			common->Warning( "jkxQ3Convert: fixture %d has unsupported pose", entity );
			success = false;
			break;
		}
		idList<surfaceMesh_t> meshes = cached;
		const idMat3		  axis =
			idAngles( pose.placedAngles[ 0 ], pose.placedAngles[ 1 ], pose.placedAngles[ 2 ] ).ToMat3( );
		const float rows[ 3 ][ 3 ] = { { axis[ 0 ].x, axis[ 0 ].y, axis[ 0 ].z },
									   { axis[ 1 ].x, axis[ 1 ].y, axis[ 1 ].z },
									   { axis[ 2 ].x, axis[ 2 ].y, axis[ 2 ].z } };
		if ( !TransformStaticMd3( meshes, pose.placedScale, rows, limits, work ) ) {
			success = false;
			break;
		}
		fixtureBeam_t beams[ 2 ];
		fixtureLens_t lenses[ 2 ];
		int			  beamCount = 0;
		for ( int meshIndex = 0; meshIndex < meshes.Num( ); ++meshIndex ) {
			surfaceMesh_t &mesh = meshes[ meshIndex ];
			if ( idStr::Icmp( mesh.shader.name, profile->beamMaterial ) == 0 ) {
				if ( beamCount == 2 || !BuildFixtureBeam( mesh, limits, work, beams[ beamCount ],
														  profile->maximumBeamResidualFraction ) ) {
					success = false;
					break;
				}
				++beamCount;
			}
		}
		if ( !success || beamCount != profile->headCount ) {
			common->Warning( "jkxQ3Convert: fixture %d beam reconstruction failed (%d/%d heads)", entity, beamCount,
							 profile->headCount );
			success = false;
			break;
		}
		idVec3 center  = vec3_origin;
		idVec3 forward = vec3_origin;
		for ( int j = 0; j < 2; ++j ) {
			if ( !ApplyModelLightSettings( *profile, beams[ j ].projector ) ||
				 !PlaceModelFixtureEmitter( meshes, *profile, limits, work, beams[ j ].projector, lenses[ j ] ) ) {
				common->Warning( "jkxQ3Convert: fixture %d head %d lens/clearance failed", entity, j );
				success = false;
				break;
			}
			for ( int k = 0; k < 3; ++k ) {
				beams[ j ].projector.origin[ k ] += pose.origin[ k ];
				center[ k ] += beams[ j ].projector.origin[ k ] * 0.5f;
				forward[ k ] += beams[ j ].projector.direction[ k ];
			}
		}
		if ( !success ) {
			break;
		}
		forward.Normalize( );
		float				   best		   = profile->associationDistance;
		float				   second	   = profile->associationDistance;
		const retainedLight_t *sourceLight = NULL;
		for ( int i = 0; i < lights.Count( ); ++i ) {
			if ( work-- == 0 ) {
				success = false;
				break;
			}
			const retainedLight_t &light = *lights.Light( i );
			const idVec3		   delta = idVec3( light.origin[ 0 ], light.origin[ 1 ], light.origin[ 2 ] ) - center;
			const float			   distance = delta.Length( );
			if ( light.targetEntity >= 0 || light.intensity <= 0 || light.protectedSource || delta * forward <= 0 ||
				 entities.Find( light.sourceEntity, "targetname" ) != NULL ) {
				continue;
			}
			if ( distance < best ) {
				second		= best;
				best		= distance;
				sourceLight = &light;
			} else if ( distance < second ) {
				second = distance;
			}
		}
		if ( !success || sourceLight == NULL || second <= best * 1.1f || replacements.Num( ) >= 256 ) {
			common->Warning( "jkxQ3Convert: fixture %d has missing/ambiguous retained light association", entity );
			success = false;
			break;
		}
		for ( int prior = 0; prior < replacements.Num( ); ++prior ) {
			const fixtureReplacement_t &previous = replacements[ prior ];
			if ( previous.sourceEntity == sourceLight->sourceEntity ) {
				success = false;
			}
		}
		if ( !success ) {
			break;
		}
		fixtureReplacement_t replacement;
		replacement.sourceEntity  = sourceLight->sourceEntity;
		replacement.fixtureEntity = entity;
		const float range		  = profile->range;
		for ( int j = 0; j < 2 && success; ++j ) {
			lightProjector_t &spot = beams[ j ].projector;
			projectorTrim_t	  trim;
			bool			  sides;
			bspModel_t		  world;
			if ( range <= spot.nearDepth || !bsp.ReadModel( 0, world ) ||
				 !TrimProjectorDepth( bsp, world, lightRaySettings_t( ), limits, work, spot, trim ) ||
				 !FitProjectorAreaSides( areas, limits, work, spot, sides, &bsp, &world, NULL, -1, true ) ) {
				common->Warning( "jkxQ3Convert: fixture %d head %d native volume fitting failed", entity, j );
				success = false;
				break;
			}
			const idStr material =
				outputNamespace.Assets( "lights" ) + outputStem + va( "/fixture_%d_%d", sourceLight->sourceEntity, j );
			const idStr depthPath = material + "_z.tga";
			const idStr xyPath	  = material + "_xy.tga";
			if ( !ExportFixtureRamp( depthPath, *profile, spot, true, &meshes[ lenses[ j ].mesh ], &lenses[ j ],
									 maskPixels, maskWidth, maskHeight, maskPeak, limits, work ) ) {
				success = false;
				break;
			}
			owned.Append( depthPath );
			if ( !ExportFixtureRamp( xyPath, *profile, spot, false, &meshes[ lenses[ j ].mesh ], &lenses[ j ],
									 maskPixels, maskWidth, maskHeight, maskPeak, limits, work ) ) {
				success = false;
				break;
			}
			owned.Append( xyPath );
			materials.Append( material + "\n{\nzeroclamp\nlightFalloffImage " + depthPath + "\n{\nmap " + xyPath +
							  "\nzeroclamp\n" );
			for ( int channel = 0; channel < 3; ++channel ) {
				static const char *channels[] = { "red", "green", "blue" };
				materials.Append( va( "%s parm%d * ( 1 + %.9g * sinTable[ %.9g + time * %.9g ] )\n",
									  channels[ channel ], channel, double( profile->pulseFraction ),
									  double( profile->pulsePhase ), double( profile->pulseHz ) ) );
			}
			materials.Append( "}\n}\n" );
			replacement.text.Append(
				va( "{\n\"classname\" \"light\"\n\"name\" \"q3_light_%d%s\"\n\"q3_source_entity\" "
					"\"%d\"\n\"q3_model_fixture\" \"%d\"\n\"q3_fixture_head\" \"%d\"\n\"q3_light_style\" "
					"\"%d\"\n\"texture\" \"%s\"\n\"q3_light_protected\" \"1\"\n",
					sourceLight->sourceEntity, j == 0 ? "" : "_head1", sourceLight->sourceEntity, entity, j,
					sourceLight->style, material.c_str( ) ) );
			AppendFixtureVector( replacement.text, "origin", spot.origin );
			float color[ 3 ];
			for ( int k = 0; k < 3; ++k ) {
				color[ k ] = profile->color[ k ] * profile->intensity;
			}
			AppendFixtureVector( replacement.text, "_color", color );
			if ( !profile->shadows ) {
				replacement.text.Append( "\"noshadows\" \"1\"\n" );
			}
			AppendFixtureVector( replacement.text, "light_target", spot.target );
			AppendFixtureVector( replacement.text, "light_right", spot.right );
			AppendFixtureVector( replacement.text, "light_up", spot.up );
			AppendFixtureVector( replacement.text, "light_start", spot.start );
			AppendFixtureVector( replacement.text, "light_end", spot.end );
			if ( sourceLight->startOff ) {
				replacement.text.Append( "\"start_off\" \"1\"\n" );
			}
			replacement.text.Append( "}\n" );
			++heads;
		}
		if ( replacements.Num( ) != 0 ) {
			report.Append( "," );
		}
		report.Append( va( "\n{\"entity\":%d,\"sourceLight\":%d,\"heads\":2,\"sourceIntensity\":%.9g,"
						   "\"attenuationRange\":%.9g,\"planeResidual\":[%.9g,%.9g]",
						   entity, sourceLight->sourceEntity, double( sourceLight->intensity ), double( range ),
						   double( beams[ 0 ].planeResidual ), double( beams[ 1 ].planeResidual ) ) );
		report.Append( va( ",\"profile\":\"%s\",\"halfAngleDegrees\":%.9g,\"intensityPerHead\":%.9g,\"pulseHz\":%.9g,"
						   "\"pulseFraction\":%.9g,\"glowMaterial\":\"%s\"}",
						   profile->sourceModel, double( profile->halfAngleDegrees ), double( profile->intensity ),
						   double( profile->pulseHz ), double( profile->pulseFraction ), profile->glowMaterial ) );
		// Extend the profile report with the actual placement and immutable mask source.
		report.StripTrailing( '}' );
		report.Append( va( ",\"maskImage\":\"%s\",\"maskSha256\":\"%s\",\"emitterAdvance\":[%.9g,%.9g]}",
						   profile->maskImage, maskHash, double( lenses[ 0 ].emitterAdvance ),
						   double( lenses[ 1 ].emitterAdvance ) ) );
		replacements.Append( replacement );
	}
	if ( success && !AppendSurfaceFixtureLights( bsp, lights, assets, areas, outputStem, limits, work, replacements,
												 owned, materials, report, heads ) ) {
		common->Warning( "jkxQ3Convert: surface fixture refresh failed" );
		success = false;
	}
	idList<int>						 removedSources;
	const mapLightRemovalSettings_t *removalSettings = FindMapLightRemovals( outputNamespace.assets, inputStem );
	if ( success && removalSettings != NULL ) {
		if ( strcmp( removalSettings->sourceBspSha256, hash ) != 0 ) {
			common->Warning( "jkxQ3Convert: map light removal table does not match source BSP identity" );
			success = false;
		}
		for ( int i = 0; i < removalSettings->count && success; ++i ) {
			const mapLightRemoval_t &removal		 = removalSettings->lights[ i ];
			bool					 replacedFixture = false;
			for ( int j = 0; j < replacements.Num( ); ++j ) {
				replacedFixture |= replacements[ j ].fixtureEntity == removal.replacementFixture;
			}
			const entityString_t *classname = entities.Find( removal.sourceEntity, "classname" );
			const entityString_t *target	= entities.Find( removal.sourceEntity, "target" );
			if ( !replacedFixture || classname == NULL || target == NULL || !entities.Equal( *classname, "light" ) ||
				 !entities.Equal( *target, removal.expectedTarget ) ) {
				common->Warning( "jkxQ3Convert: map light removal %d failed source/replacement validation",
								 removal.sourceEntity );
				success = false;
				break;
			}
			removedSources.Append( removal.sourceEntity );
		}
	}
	int			  removedCount = 0;
	idFile_Memory map;
	const idStr	  materialFile = outputNamespace.Assets( "materials" ) + outputStem + "_fixtures.mtr";
	const idStr	  reportFile   = output + ".fixtures.json";
	if ( replacements.Num( ) == 0 ) {
		common->Warning( "jkxQ3Convert: fixture-refresh found no supported fixtures" );
		success = false;
	}
	if ( success ) {
		success = SpliceFixtureLights( original, replacements, removedSources, removedCount, map, limits ) &&
				  PublishGeneratedFile( materialFile, materials.c_str( ), materials.Length( ) );
		if ( success ) {
			owned.Append( materialFile );
		}
	}
	idStrList companions;
	report.Append(
		va( "\n],\"convertedSourceLights\":%d,\"projectorHeads\":%d,\"removedFromScene\":%d,\"mapLightRemovals\":[",
			replacements.Num( ), heads, removedCount ) );
	for ( int i = 0; i < removedSources.Num( ); ++i ) {
		const mapLightRemoval_t &removal = removalSettings->lights[ i ];
		report.Append( va( "%s{\"sourceEntity\":%d,\"replacementFixture\":%d,\"reason\":\"%s\"}", i == 0 ? "" : ",",
						   removal.sourceEntity, removal.replacementFixture, removal.reason ) );
	}
	report.Append( "]}\n" );
	if ( success ) {
		success = PublishGeneratedFile( reportFile, report.c_str( ), report.Length( ) );
		if ( success ) {
			owned.Append( reportFile );
		}
	}
	if ( success ) {
		success = CopyRefreshCompanions( input, output, companions ) &&
				  PublishGeneratedFile( output + ".map", map.GetDataPtr( ), map.Length( ) );
	}
	if ( !success ) {
		for ( int i = 0; i < owned.Num( ); ++i ) {
			fileSystem->RemoveFileChecked( owned[ i ] );
		}
		for ( int i = 0; i < companions.Num( ); ++i ) {
			fileSystem->RemoveFileChecked( companions[ i ] );
		}
		common->Warning( "jkxQ3Convert: fixture-refresh failed; no replacement scene published" );
		return;
	}
	common->Printf( "jkxQ3Convert: fixture-refresh converted %d source lights into %d fixture projectors in "
					"%s.map; removed %d listed map lights\n",
					replacements.Num( ), heads, output.c_str( ), removedCount );
}

static void RefreshRetainedLighting( const idCmdArgs &args, const bspView_t &bsp, const idList<unsigned char> &source,
									 bool grouped, bool bakeOnly, bool trimLights, bool trimStaticModels,
									 const char *triangleBase ) {
	const char *inputStem  = args.Argv( 3 );
	const char *outputStem = args.Argv( 4 );
	if ( !idGameDirPolicy::IsPortableSegment( inputStem ) || !idGameDirPolicy::IsPortableSegment( outputStem ) ||
		 strchr( inputStem, '.' ) != NULL || strchr( outputStem, '.' ) != NULL || strlen( inputStem ) > 100 ||
		 strlen( outputStem ) > 100 || idStr::Icmp( inputStem, outputStem ) == 0 ) {
		common->Warning( "jkxQ3Convert: light-refresh requires distinct portable map stems" );
		return;
	}
	mapSettings_t settings;
	settings.groupPoints	= grouped;
	settings.bakeOnlyPoints = bakeOnly;
	lightRaySettings_t trim;
	if ( trimLights ) {
		char *spacingEnd;
		char *depthEnd;
		trim.spacing		= strtod( args.Argv( 6 ), &spacingEnd );
		trim.referenceDepth = strtod( args.Argv( 7 ), &depthEnd );
		if ( *spacingEnd != '\0' || *depthEnd != '\0' || PointTrimSegments( trim ) == 0 ) {
			common->Warning( "jkxQ3Convert: light-refresh requires a positive trim grid of at most 51 segments" );
			return;
		}
		settings.pointTrim = &trim;
		settings.spotTrim  = &trim;
		if ( UsesDenseLightRays( &trim ) ) {
			settings.geometry.limits.maximumReferences = DENSE_LIGHT_TRACE_REFERENCE_LIMIT;
		}
	}
	const idStr inputBase  = outputNamespace.Map( inputStem );
	const idStr outputBase = outputNamespace.Map( outputStem );
	const idStr output	   = outputBase + ".map";
	const idStr pending	   = output + ".pending";
	if ( GridPathExists( output ) || GridPathExists( pending ) || !RefreshCompanionSlotsAvailable( outputBase ) ) {
		common->Warning( "jkxQ3Convert: light-refresh output already exists: %s", output.c_str( ) );
		return;
	}
	char hash[ 65 ];
	HashSourceBytes( source, hash );
	const idStr header = va( "{\n\"version\":1,\n\"stringEncoding\":\"source-bytes-as-U+0000-U+00FF\",\n"
							 "\"sourceBspSha256\":\"%s\",",
							 hash );
	{
		idFileLocal provenance( fileSystem->OpenFileRead( inputBase + ".entities.json", false ) );
		char		prefix[ 256 ];
		if ( static_cast<idFile *>( provenance ) == NULL ||
			 provenance->Read( prefix, header.Length( ) ) != header.Length( ) ||
			 memcmp( prefix, header.c_str( ), header.Length( ) ) != 0 ) {
			common->Warning( "jkxQ3Convert: light-refresh BSP does not match map provenance" );
			return;
		}
	}
	entityView_t	   entities;
	retainedLightSet_t lights;
	if ( !entities.Open( bsp ) || !lights.Open( entities, source.Num( ) ) || lights.Count( ) == 0 ) {
		common->Warning( "jkxQ3Convert: light-refresh requires a valid retained BSP light set" );
		return;
	}
	settings.retainedLights = &lights;
	settings.geometry.limits.memoryLimit -= source.Num( );
	const idStr prefix			= outputNamespace.Assets( "lights" ) + inputStem;
	settings.surfaceLightPrefix = prefix.c_str( );
	if ( ( grouped && ( declManager->FindMaterial( prefix + "/sublight_fit", false ) == NULL ||
						declManager->FindMaterial( prefix + "/spot/sublight_fit", false ) == NULL ) ) ||
		 ( bakeOnly && declManager->FindMaterial( prefix + "/bake_point", false ) == NULL ) ) {
		common->Warning( "jkxQ3Convert: light-refresh requires the source scene's generated light-role materials" );
		return;
	}
	idList<char> original;
	{
		idFileLocal input( fileSystem->OpenFileRead( inputBase + ".map", false ) );
		const int	length = static_cast<idFile *>( input ) != NULL ? input->Length( ) : 0;
		if ( length <= 0 || length > 64 * 1024 * 1024 ||
			 uint64_t( length ) > settings.geometry.limits.memoryLimit / 3 ) {
			common->Warning( "jkxQ3Convert: light-refresh input map is missing or exceeds its memory budget" );
			return;
		}
		original.SetNum( length );
		if ( input->Read( original.Ptr( ), length ) != length ) {
			common->Warning( "jkxQ3Convert: light-refresh input map read failed" );
			return;
		}
	}
	worldTriangleTrace_t staticTrace;
	if ( trimStaticModels || triangleBase != NULL ) {
		// Charge the input bytes retained during the splice as well.
		const uint64_t retained = uint64_t( original.NumAllocated( ) ) + entities.MemoryBytes( );
		if ( retained >= settings.geometry.limits.memoryLimit ) {
			return;
		}
		settings.geometry.limits.memoryLimit -= size_t( retained );
		if ( !BuildRetainedLightTrace( inputBase, bsp, settings, trimStaticModels, triangleBase, staticTrace ) ) {
			common->Warning( "jkxQ3Convert: light-refresh could not build the requested triangle occlusion" );
			return;
		}
	}
	idFile_Memory replacement;
	mapReport_t	  report;
	if ( !WriteRetainedMapLights( bsp, replacement, settings, report ) ) {
		common->Warning( "jkxQ3Convert: light-refresh could not regenerate retained lights (%d, source light %d, "
						 "work %llu/%llu)",
						 int( report.error ), report.failedLightEntity,
						 static_cast<unsigned long long>( report.references ),
						 static_cast<unsigned long long>( settings.geometry.limits.maximumReferences ) );
		return;
	}
	bool success;
	{
		idFileLocal candidate( fileSystem->OpenFileWrite( pending ) );
		success = static_cast<idFile *>( candidate ) != NULL &&
				  SpliceRetainedMapLights( original.Ptr( ), original.Num( ), replacement.GetDataPtr( ),
										   replacement.Length( ), *candidate, settings, report ) &&
				  candidate->Sync( );
	}
	idList<idStr> companions;
	if ( !success || !CopyRefreshCompanions( inputBase, outputBase, companions ) ||
		 !fileSystem->PromoteFile( pending, output ) ) {
		fileSystem->RemoveFileChecked( pending );
		for ( int i = 0; i < companions.Num( ); ++i ) {
			fileSystem->RemoveFileChecked( companions[ i ] );
		}
		if ( report.error == MAP_LIGHT_ROLE_CONFLICT ) {
			common->Warning(
				"jkxQ3Convert: light-refresh needs group-points and/or bake-only-points to retain source roles" );
			return;
		}
		common->Warning( "jkxQ3Convert: light-refresh rejected the map or could not publish output (%d)",
						 int( report.error ) );
		return;
	}
	common->Printf( "jkxQ3Convert: refreshed %d retained lights in %s\n", report.retainedLights, output.c_str( ) );
}

static void RefreshSurfaceLighting( const idCmdArgs &args, const bspView_t &bsp, const idList<unsigned char> &source,
									bool trimDepth, bool trimAreas, bool trimTriangles, bool trimStaticModels,
									bool refreshMovers ) {
	const char *inputStem  = args.Argv( 3 );
	const char *outputStem = args.Argv( 4 );
	if ( !idGameDirPolicy::IsPortableSegment( inputStem ) || !idGameDirPolicy::IsPortableSegment( outputStem ) ||
		 strchr( inputStem, '.' ) != NULL || strchr( outputStem, '.' ) != NULL || strlen( inputStem ) > 100 ||
		 strlen( outputStem ) > 100 || idStr::Icmp( inputStem, outputStem ) == 0 ) {
		common->Warning( "jkxQ3Convert: surface-refresh requires distinct portable map stems" );
		return;
	}
	lightRaySettings_t trim;
	if ( trimDepth ) {
		char *spacingEnd;
		char *depthEnd;
		trim.spacing		= strtod( args.Argv( 7 ), &spacingEnd );
		trim.referenceDepth = strtod( args.Argv( 8 ), &depthEnd );
		if ( *spacingEnd != '\0' || *depthEnd != '\0' || PointTrimSegments( trim ) == 0 ) {
			common->Warning( "jkxQ3Convert: surface-refresh requires a positive trim grid of at most 51 segments" );
			return;
		}
	}
	const idStr inputBase  = outputNamespace.Map( inputStem );
	const idStr outputBase = outputNamespace.Map( outputStem );
	const idStr material   = outputNamespace.Assets( "materials" ) + outputStem + "_surface_lights.mtr";
	if ( GridPathExists( outputBase + ".map" ) || GridPathExists( outputBase + ".map.pending" ) ||
		 GridPathExists( outputBase + ".proc" ) || GridPathExists( outputBase + ".mapc" ) ||
		 GridPathExists( material ) || GridPathExists( material + ".pending" ) ||
		 !RefreshCompanionSlotsAvailable( outputBase ) ) {
		common->Warning( "jkxQ3Convert: surface-refresh requires a fresh output namespace" );
		return;
	}
	char hash[ 65 ];
	HashSourceBytes( source, hash );
	const idStr header = va( "{\n\"version\":1,\n\"stringEncoding\":\"source-bytes-as-U+0000-U+00FF\",\n"
							 "\"sourceBspSha256\":\"%s\",",
							 hash );
	{
		idFileLocal provenance( fileSystem->OpenFileRead( inputBase + ".entities.json", false ) );
		char		prefix[ 256 ];
		if ( static_cast<idFile *>( provenance ) == NULL ||
			 provenance->Read( prefix, header.Length( ) ) != header.Length( ) ||
			 memcmp( prefix, header.c_str( ), header.Length( ) ) != 0 ) {
			common->Warning( "jkxQ3Convert: surface-refresh BSP does not match map provenance" );
			return;
		}
	}
	idList<char> original;
	{
		idFileLocal input( fileSystem->OpenFileRead( inputBase + ".map", false ) );
		const int	length = static_cast<idFile *>( input ) != NULL ? input->Length( ) : 0;
		if ( length <= 0 || length > 64 * 1024 * 1024 ||
			 uint64_t( length ) * 3 + source.Num( ) >= bspSettings_t( ).memoryLimit ) {
			common->Warning( "jkxQ3Convert: surface-refresh input map is missing or exceeds its memory budget" );
			return;
		}
		original.SetNum( length );
		if ( input->Read( original.Ptr( ), length ) != length ) {
			common->Warning( "jkxQ3Convert: surface-refresh input map read failed" );
			return;
		}
	}
	const bool kejimPost = strcmp( hash, "7758dd300182c96fc99bba3aa65ef2fba48daacf77d10a66af3c98429725fa48" ) == 0;
	idStr	 proc;
	uint32_t crc = 0;
	bool	 inlineWorld = false;
	idMapFile  native;
	if ( refreshMovers && !kejimPost ) {
		common->Warning( "jkxQ3Convert: refresh-movers has no verified adapter for this BSP" );
		return;
	}
	const uint64_t nativeBytes = trimAreas || refreshMovers ? uint64_t( original.Num( ) ) * 3 : 0;
	if ( uint64_t( source.Num( ) ) + uint64_t( original.NumAllocated( ) ) + nativeBytes >=
		 bspSettings_t( ).memoryLimit ) {
		common->Warning( "jkxQ3Convert: surface-refresh native map exceeds its memory budget" );
		return;
	}
	if ( ( trimAreas || refreshMovers ) && ( GridPathExists( inputBase + ".map" + Lexer::sCompiledFileSuffix ) ||
											 !native.Parse( inputBase.c_str( ), true, false, false ) ) ) {
		common->Warning( "jkxQ3Convert: surface-refresh requires the original text MAP" );
		return;
	}
	mapScriptRunner_t		 ramp		 = { };
	const mapScriptRunner_t *refreshRamp = NULL;
	if ( refreshMovers ) {
		if ( native.FindEntity( "q3_mover_296" ) == NULL ) {
			common->Warning( "jkxQ3Convert: refresh-movers requires the existing native exit ramp" );
			return;
		}
		entityView_t entities;
		char		 modelName[ 16 ];
		bool		 hasOrigin;
		if ( !entities.Open( bsp ) || !RunnerText( entities, 296, "model", modelName, sizeof( modelName ) ) ||
			 strcmp( modelName, "*125" ) != 0 ||
			 !RunnerText( entities, 296, "script_targetname", ramp.scriptTargetName,
						  sizeof( ramp.scriptTargetName ) ) ||
			 strcmp( ramp.scriptTargetName, "exit_ramp" ) != 0 ||
			 !entities.Vector( 296, "origin", ramp.origin, hasOrigin ) || !hasOrigin ) {
			common->Warning( "jkxQ3Convert: surface-refresh cannot verify the source exit ramp" );
			return;
		}
		ramp.sourceEntity  = 296;
		ramp.usableModel   = 125;
		ramp.scriptedMover = true;
		refreshRamp		   = &ramp;
	}
	if ( trimAreas ) {
		proc			= inputBase + ".proc";
		idStr alternate = inputBase;
		alternate.SetFileExtension( MD5R_PROC_FILE_EXT );
		if ( GridPathExists( alternate ) || GridPathExists( alternate + Lexer::sCompiledFileSuffix ) ||
			 GridPathExists( proc + Lexer::sCompiledFileSuffix ) ) {
			common->Warning( "jkxQ3Convert: surface-refresh requires the original text MAP and classic PROC" );
			return;
		}
		if ( trimStaticModels && ( GridPathExists( inputBase + ".ent" ) || GridPathExists( inputBase + ".entx" ) ) ) {
			common->Warning( "jkxQ3Convert: static model trimming requires a MAP without entity overrides" );
			return;
		}
		crc = native.GetGeometryCRC( );
		inlineWorld = MapInlinesSourceWorld( native );
	}
	ExportLitScene( bsp, source.Ptr( ), 0, outputStem, args.Argv( 5 ), NULL, trimDepth ? &trim : NULL, true, false,
					false, trimAreas ? proc.c_str( ) : NULL, crc, inlineWorld, false, NULL, trimTriangles, &original,
					kejimPost, inputBase.c_str( ), trimStaticModels ? &native : NULL, nativeBytes, refreshRamp, NULL,
					false, args.Argv( 2 ) );
}

static const char *const playerBryarRequired[] = {
	"def/default_imperial.def",
	"models/jk2/bryar_world.md5mesh",
	"sound/jk2/bryar_primary.wav",
	"def/bryar_view.def",
	"models/jk2/bryar_view.md5mesh",
	"models/jk2/bryar_view_idle.md5anim",
	"models/jk2/bryar_view_fire.md5anim",
	"models/jk2/bryar_view_putaway.md5anim",
	"models/jk2/bryar_view_raise.md5anim",
};

static const char *const playerBryarOutputs[] = {
	"sound/jk2/bryar_player_alt_fire.wav",
	"sound/jk2/bryar_player_charge.wav",
	"textures/jk2/bryar_front.jpg",
	"textures/jk2/bryar_side.jpg",
	"textures/jk2/bryar_blob.tga",
	"textures/jk2/bryar_icon.tga",
	"textures/jk2/bryar_glow.jpg",
	"sound/player_bryar.sndshd",
	"materials/jk2/player_bryar.mtr",
	"effects/jk2/bryar_flash.fx",
	"effects/jk2/bryar_altflash.fx",
	"effects/jk2/bryar_impact.fx",
	"def/player_bryar.def",
};

static bool HasPlayerBryarBundle( ) {
	for ( const char *path : playerBryarRequired ) {
		if ( fileSystem->ReadFile( path, NULL ) <= 0 ) {
			common->Warning( "jkxQ3Convert: player Bryar requires '%s'", path );
			return false;
		}
	}
	return true;
}

static bool HasPlayerBryarSceneBundle( ) {
	if ( !HasPlayerBryarBundle( ) ) {
		return false;
	}
	for ( const char *path : playerBryarOutputs ) {
		if ( fileSystem->ReadFile( path, NULL ) <= 0 ) {
			common->Warning( "jkxQ3Convert: run jk2-player-bryar before scene export; missing '%s'", path );
			return false;
		}
	}
	return true;
}

static void ExportJK2PlayerBryar( const char *base ) {
	if ( !HasPlayerBryarBundle( ) ) {
		return;
	}
	for ( const char *path : playerBryarOutputs ) {
		if ( fileSystem->ReadFile( path, NULL ) >= 0 ||
			 fileSystem->ReadFile( idStr( path ) + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: player Bryar output already exists: '%s'", path );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	const char *const sourceSounds[] = { "sound/weapons/bryar/alt_fire.mp3", "sound/weapons/bryar/altcharge.mp3" };
	const char *const sourceImages[] = { "gfx/effects/bryarfrontflash.jpg", "gfx/effects/bryarsideflash.jpg",
										 "gfx/effects/bryar_blob.tga", "gfx/hud/w_icon_briar.tga",
										 "gfx/effects/whiteglow.jpg" };
	uint64_t		  outputBudget	 = 2u * 1024u * 1024u;
	uint64_t		  workBudget	 = bspSettings_t( ).maximumReferences;
	int				  written		 = 0;
	for ( const char *source : sourceSounds ) {
		assetReference_t reference;
		if ( !ResolveIcarusSound( assets, source, reference ) ||
			 !ExportResolvedSound( assets, reference, playerBryarOutputs[ written ], 256u * 1024u, &outputBudget,
								   &workBudget ) ) {
			break;
		}
		++written;
	}
	if ( written == 2 ) {
		for ( const char *source : sourceImages ) {
			assetReference_t reference;
			idList<byte>	 bytes;
			if ( !assets.Find( source, reference ) || !assets.Read( reference, bytes, 128u * 1024u ) ||
				 !PublishGeneratedFile( playerBryarOutputs[ written ], bytes.Ptr( ), bytes.Num( ) ) ) {
				break;
			}
			++written;
		}
	}
	static const char sound[]	  = "bryar_player_alt_fire\n{\nsound/jk2/bryar_player_alt_fire.wav\n}\n"
									"bryar_player_charge\n{\nsound/jk2/bryar_player_charge.wav\n}\n";
	static const char materials[] = "jkx/bryar/front\n{\ntranslucent\nnoShadows\ntwoSided\n"
									"{\nblend add\nmap textures/jk2/bryar_front.jpg\nclamp\nvertexColor\n}\n}\n"
									"jkx/bryar/side\n{\ntranslucent\nnoShadows\ntwoSided\n"
									"{\nblend add\nmap textures/jk2/bryar_side.jpg\nclamp\nvertexColor\n}\n}\n"
									"jkx/bryar/blob\n{\ntranslucent\nnoShadows\ntwoSided\n"
									"{\nblend add\nmap textures/jk2/bryar_blob.tga\nclamp\nvertexColor\n}\n}\n"
									"jkx/bryar/bolt_core\n{\ntranslucent\nnoShadows\ntwoSided\n"
									"{\nblend blend\nmap textures/jk2/bryar_blob.tga\nclamp\ncolored\n}\n}\n"
									"jkx/bryar/bolt_glow\n{\ntranslucent\nnoShadows\ntwoSided\n"
									"{\nblend add\nmap textures/jk2/bryar_glow.jpg\nclamp\ncolored\n}\n}\n";
	// Range midpoints from effects/bryar/shot.efx and crackleshot.efx.
	static const char definition[] =
		"entityDef player_bryar\n{\n\"inherit\" \"player_marine\"\n"
		"\"def_weapon0\" \"weapon_bryar\"\n\"weapon\" \"weapon_bryar\"\n"
		"\"ammo_blaster\" \"300\"\n\"max_ammo_blaster\" \"300\"\n}\n"
		"entityDef bryar_view_style\n{\n\"viewoffset\" \"0 0 0\"\n}\n"
		"entityDef weapon_bryar\n{\n\"inherit\" \"weapon_blaster\"\n"
		"\"weaponclass\" \"jkxWeaponBryar\"\n\"model_view\" \"bryar_view_model\"\n"
		"\"model_world\" \"bryar_world_model\"\n\"joint_attach\" \"PST_ATTACHER\"\n"
		"\"joint_view_barrel\" \"tag_flash\"\n\"joint_view_flash\" \"tag_flash\"\n"
		"\"def_viewStyle\" \"bryar_view_style\"\n\"def_viewStyle1\" \"bryar_view_style\"\n"
		"\"flashColor\" \"0.85 0.65 0.1\"\n\"flashViewOffset\" \"0 0 0\"\n"
		"\"launchFromBarrel\" \"1\"\n\"zoomFov\" \"-1\"\n\"clipSize\" \"0\"\n"
		"\"ammoType\" \"ammo_blaster\"\n\"ammoRequired\" \"1\"\n\"fireRate\" \"0.4\"\n\"altFireRate\" \"0.4\"\n"
		"\"def_projectile\" \"bryar_player_projectile\"\n"
		"\"def_altprojectile\" \"bryar_player_projectile_alt\"\n"
		"\"def_npcprojectile\" \"bryar_imperial_projectile\"\n"
		"\"snd_fire\" \"bryar_primary\"\n\"snd_alt_fire\" \"bryar_player_alt_fire\"\n"
		"\"snd_charge\" \"bryar_player_charge\"\n\"inv_icon\" \"textures/jk2/bryar_icon\"\n"
		"\"fx_muzzleflash\" \"effects/jk2/bryar_flash.fx\"\n"
		"\"fx_altmuzzleflash\" \"effects/jk2/bryar_altflash.fx\"\n"
		"\"fx_muzzleflash_world\" \"\"\n\"fx_altmuzzleflash_world\" \"\"\n}\n"
		"entityDef bryar_player_projectile\n{\n\"corpse_impacts\" \"1\"\n\"inherit\" \"projectile_blaster\"\n"
		"\"spawnclass\" \"jkxBoltProjectile\"\n\"def_bolt\" \"bolt_bryar\"\n"
		"\"def_damage\" \"damage_bryar_player\"\n\"def_splash_damage\" \"\"\n"
		"\"velocity\" \"1800 0 0\"\n\"fuse\" \"10\"\n\"snd_fly\" \"\"\n"
		"\"fx_fly\" \"\"\n\"model\" \"\"\n\"mtr_light_shader\" \"lights/defaultPointLight\"\n"
		"\"light_radius\" \"96\"\n\"light_color\" \"0.85 0.65 0.1\"\n"
		"\"fx_impact\" \"effects/jk2/bryar_impact.fx\"\n}\n"
		"entityDef bryar_player_projectile_alt\n{\n\"inherit\" \"bryar_player_projectile\"\n"
		"\"def_bolt_charged\" \"bolt_bryar_charge\"\n}\n"
		"entityDef bolt_bryar\n{\n\"layers\" \"3\"\n"
		"\"layer0_extent\" \"8 -80 1\"\n\"layer0_color\" \"1 1 1 0.65\"\n"
		"\"layer0_material\" \"jkx/bryar/bolt_core\"\n"
		"\"layer1_extent\" \"16 -90 2.25\"\n\"layer1_color\" \"0.85 0.65 0.1 0.9\"\n"
		"\"layer1_material\" \"jkx/bryar/bolt_glow\"\n"
		"\"layer2_sprite\" \"1\"\n\"layer2_extent\" \"-8 0 3.4\"\n"
		"\"layer2_color\" \"0.85 0.65 0.1 1\"\n\"layer2_material\" \"jkx/bryar/bolt_glow\"\n}\n"
		"entityDef bolt_bryar_charge\n{\n\"inherit\" \"bolt_bryar\"\n\"layers\" \"5\"\n"
		"\"layer3_extent\" \"20 -100 7.75\"\n\"layer3_color\" \"0.9 0.75 0.3 0.4\"\n"
		"\"layer3_material\" \"jkx/bryar/bolt_glow\"\n"
		"\"layer4_sprite\" \"1\"\n\"layer4_extent\" \"-8 0 13.4\"\n"
		"\"layer4_color\" \"0.45 0.35 0.05 1\"\n\"layer4_material\" \"jkx/bryar/bolt_glow\"\n}\n"
		"entityDef damage_bryar_player\n{\n\"impact_push\" \"300\"\n\"inherit\" \"damage_blaster\"\n\"damage\" "
		"\"14\"\n\"scaleEntityDamage\" \"1\"\n}\n";
	const char *const effectNames[]	 = { "flash", "altflash", "impact" };
	const char *const effectImages[] = { "front", "side", "blob" };
	const char *const effectSizes[]	 = { "6,6", "10,10", "8,8" };
	const char *const effectTimes[]	 = { "0.08,0.08", "0.13,0.13", "0.16,0.16" };
	const char *const texts[]		 = { sound, materials };
	if ( written == 7 ) {
		for ( const char *text : texts ) {
			if ( !PublishGeneratedFile( playerBryarOutputs[ written ], text, strlen( text ) ) ) {
				break;
			}
			++written;
		}
	}
	if ( written == 9 ) {
		// Use the original sprite images. Native BSE sprites approximate Raven's EFX envelopes.
		for ( int i = 0; i < 3; ++i ) {
			idStr effect = va( "effect effects/jk2/bryar_%s\n{\nsize 128\n"
							   "spawner \"sprite\"\n{\ncount 1,1\nsprite\n{\n"
							   "duration %s\nblend add\nmaterial \"jkx/bryar/%s\"\n"
							   "start { size { point %s } fade { point 1 } }\n"
							   "motion { fade { envelope linear } }\nend { fade { point 0 } }\n}\n}\n}\n",
							   effectNames[ i ], effectTimes[ i ], effectImages[ i ], effectSizes[ i ] );
			if ( !PublishGeneratedFile( playerBryarOutputs[ written ], effect.c_str( ), effect.Length( ) ) ) {
				break;
			}
			++written;
		}
	}
	if ( written == 12 &&
		 PublishGeneratedFile( playerBryarOutputs[ written ], definition, sizeof( definition ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported native player Bryar definitions, retail sounds and bolt profiles\n" );
		return;
	}
	while ( written > 0 ) {
		--written;
		if ( !fileSystem->RemoveFileChecked( playerBryarOutputs[ written ] ) ) {
			common->Warning( "jkxQ3Convert: cannot remove failed Bryar output '%s'", playerBryarOutputs[ written ] );
		}
	}
	common->Warning( "jkxQ3Convert: player Bryar asset bundle export failed" );
}

static void ExportJK2PostHallExplosions( const char *base ) {
	static const char *const sounds[]  = { "sound/weapons/rocket/hit_wall.wav",
										   "sound/weapons/explosions/explosion_huge3.mp3" };
	static const char *const images[]  = { "gfx/exp/rocket_3.jpg", "gfx/misc/exp01_2.jpg", "gfx/misc/steam2.jpg" };
	static const char *const outputs[] = {
		"sound/jk2/post_hall_rocket.wav",
		"sound/jk2/post_hall_huge3.wav",
		"textures/jk2/post_hall_rocket.jpg",
		"textures/jk2/post_hall_glow.jpg",
		"textures/jk2/post_hall_dust.jpg",
		"sound/post_hall_explosions.sndshd",
		"materials/jk2/post_hall_explosions.mtr",
		POST_HALL_EXPLOSIONS[ 0 ],
		POST_HALL_EXPLOSIONS[ 1 ],
		POST_HALL_EXPLOSIONS[ 2 ],
	};
	for ( const char *path : outputs ) {
		if ( fileSystem->ReadFile( path, NULL ) >= 0 ||
			 fileSystem->ReadFile( idStr( path ) + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: Post hall explosion output already exists: '%s'", path );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	uint64_t outputBudget = 2u * 1024u * 1024u;
	uint64_t workBudget	  = bspSettings_t( ).maximumReferences;
	int		 written	  = 0;
	for ( const char *source : sounds ) {
		assetReference_t reference;
		if ( !ResolveIcarusSound( assets, source, reference ) ||
			 !ExportResolvedSound( assets, reference, outputs[ written ], 256u * 1024u, &outputBudget, &workBudget ) ) {
			break;
		}
		++written;
	}
	if ( written == 2 ) {
		for ( const char *source : images ) {
			assetReference_t reference;
			idList<byte>	 bytes;
			if ( !assets.Find( source, reference ) || !assets.Read( reference, bytes, 128u * 1024u ) ||
				 !PublishGeneratedFile( outputs[ written ], bytes.Ptr( ), bytes.Num( ) ) ) {
				break;
			}
			++written;
		}
	}
	static const char soundDecls[] =
		"post_hall_rocket\n{\nminDistance 345.6\nmaxDistance 595.6\nsound/jk2/post_hall_rocket.wav\n}\n"
		"post_hall_ion_rocket\n{\nminDistance 691.2\nmaxDistance "
		"1191.2\nsound/jk2/post_hall_rocket.wav\n}\n"
		"post_hall_huge3\n{\nminDistance 345.6\nmaxDistance 595.6\nsound/jk2/post_hall_huge3.wav\n}\n";
	static const char materialDecls[] =
		"jkx/hall_explosion/rocket\n{\ntranslucent\nnoShadows\ntwoSided\n"
		"{\nblend add\nmap textures/jk2/post_hall_rocket.jpg\nclamp\nvertexColor\n}\n}\n"
		"jkx/hall_explosion/glow\n{\ntranslucent\nnoShadows\ntwoSided\n"
		"{\nblend add\nmap textures/jk2/post_hall_glow.jpg\nclamp\nvertexColor\n}\n}\n"
		"jkx/hall_explosion/dust\n{\ntranslucent\nnoShadows\ntwoSided\n"
		"{\nblend add\nmap textures/jk2/post_hall_dust.jpg\nclamp\nvertexColor\n}\n}\n";
	const char *const decls[] = { soundDecls, materialDecls };
	if ( written == 5 ) {
		for ( const char *decl : decls ) {
			if ( !PublishGeneratedFile( outputs[ written ], decl, int( strlen( decl ) ) ) ) {
				break;
			}
			++written;
		}
	}
	if ( written == 7 ) {
		// Raven's per-particle distribution, animated rocket material, decals and light are not reproduced by these sprites.
		static const struct {
			const char *name;
			const char *blastMaterial;
			const char *blastCount;
			const char *blastStart;
			const char *blastLife;
			const char *blastSize;
			const char *blastBounds;
			const char *smokeCount;
			const char *smokeStart;
			const char *smokeLife;
			const char *smokeSize;
			const char *smokeBounds;
			const char *cues;
		} recipes[] = {
			{ "huge", "rocket", "60,60", "0,1", "1.15,1.15", "128,128", "-60,-120,-120,180,120,120", "10,10", "0.3,0.3",
			  "1.5,2.5", "100,100", "0,-100,-100,120,100,100",
			  "sound \"rocket1\" { soundShader \"post_hall_rocket\" }\n"
			  "sound \"rocket2\" { soundShader \"post_hall_rocket\" }\n" },
			{ "small", "glow", "5,5", "0,0.15", "0.7,2", "36,36", "0,-20,-20,5,20,20", "6,6", "0.05,0.3", "1.5,3",
			  "44,44", "0,-25,-25,20,25,25", "" },
			{ "ion", "rocket", "35,35", "0,1.5", "1.15,1.15", "128,128", "-60,-120,-120,180,120,120", "8,8", "1.3,1.5",
			  "1.8,2.5", "100,100", "0,-100,-100,120,100,100",
			  "sound \"rocket\" { soundShader \"post_hall_ion_rocket\" }\n"
			  "sound \"boom2\" { soundShader \"post_hall_huge3\" }\n" },
		};

		for ( int i = 0; i < 3; ++i ) {
			idStr effect =
				va( "effect effects/jk2/post_hall_%s\n{\nsize 256\n"
					"spawner \"blast\"\n{\nstart %s\ncount %s\nsprite\n{\nduration %s\nblend add\n"
					"material \"jkx/hall_explosion/%s\"\n"
					"start { position { box %s } size { point %s } fade { point 0.8 } }\n"
					"motion { fade { envelope linear } }\nend { fade { point 0 } }\n}\n}\n"
					"spawner \"smoke\"\n{\nstart %s\ncount %s\nsprite\n{\nduration %s\nblend add\n"
					"material \"jkx/hall_explosion/dust\"\n"
					"start { position { box %s } velocity { box 5,-12,-12,24,12,12 } size { point %s } fade { point "
					"0.28 } }\n"
					"motion { fade { envelope linear } }\nend { fade { point 0 } }\n}\n}\n%s}\n",
					recipes[ i ].name, recipes[ i ].blastStart, recipes[ i ].blastCount, recipes[ i ].blastLife,
					recipes[ i ].blastMaterial, recipes[ i ].blastBounds, recipes[ i ].blastSize,
					recipes[ i ].smokeStart, recipes[ i ].smokeCount, recipes[ i ].smokeLife, recipes[ i ].smokeBounds,
					recipes[ i ].smokeSize, recipes[ i ].cues );
			if ( !PublishGeneratedFile( outputs[ written ], effect.c_str( ), effect.Length( ) ) ) {
				break;
			}
			++written;
		}
	}
	if ( written == int( sizeof( outputs ) / sizeof( outputs[ 0 ] ) ) ) {
		common->Printf( "jkxQ3Convert: exported Post hall explosion cues and native sprite approximations\n" );
		return;
	}
	while ( written > 0 ) {
		--written;
		if ( !fileSystem->RemoveFileChecked( outputs[ written ] ) ) {
			common->Warning( "jkxQ3Convert: cannot remove failed Post hall explosion output '%s'", outputs[ written ] );
		}
	}
	common->Warning( "jkxQ3Convert: Post hall explosion bundle export failed" );
}

static const char *const e11EffectOutputs[] = {
	"textures/jk2/e11_blob.tga",	 "textures/jk2/e11_glow.jpg", "textures/jk2/e11_flash.jpg",
	"materials/jk2/e11_effects.mtr", "effects/jk2/e11_flash.fx",  "def/e11_effects.def",
};

static void ExportJK2E11Effects( const char *base ) {
	for ( const char *path : e11EffectOutputs ) {
		if ( fileSystem->ReadFile( path, NULL ) >= 0 ||
			 fileSystem->ReadFile( idStr( path ) + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: E-11 effect output already exists: %s", path );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	// Raven effects/blaster/shot.efx and muzzle_flash.efx use these retail
	// images. Native beam widths and colors use the authored range midpoints.
	const char *const images[] = { "gfx/effects/blaster_blob.tga", "gfx/effects/whiteglow.jpg",
								   "gfx/effects/blasterfrontflash.jpg" };
	const char		  materials[] = "jkx/e11/core\n{\ntranslucent\nnoShadows\ntwoSided\n"
									"{\nblend blend\nmap textures/jk2/e11_blob.tga\nclamp\ncolored\n}\n}\n"
									"jkx/e11/glow\n{\ntranslucent\nnoShadows\ntwoSided\n"
									"{\nblend add\nmap textures/jk2/e11_glow.jpg\nclamp\ncolored\n}\n}\n"
									"jkx/e11/flash\n{\ntranslucent\nnoShadows\ntwoSided\n"
									"{\nblend add\nmap textures/jk2/e11_flash.jpg\nclamp\nvertexColor\n}\n}\n";
	const char flash[]		= "effect effects/jk2/e11_flash\n{\nsize 128\nspawner \"flash\"\n{\ncount 1,1\nsprite\n{\n"
							  "duration 0.03,0.03\nblend add\nmaterial \"jkx/e11/flash\"\n"
							  "start { size { point 18.5,18.5 } fade { point 0.9 } }\n"
							  "motion { fade { envelope linear } }\nend { fade { point 0.5 } }\n}\n}\n}\n";
	const char definition[] = "entityDef bolt_e11\n{\n\"layers\" \"3\"\n"
							  "\"layer0_extent\" \"8 -80 1.5\"\n\"layer0_color\" \"1 1 1 0.65\"\n"
							  "\"layer0_material\" \"jkx/e11/core\"\n"
							  "\"layer1_extent\" \"16 -90 4.5\"\n\"layer1_color\" \"0.75 0.1 0.1 0.9\"\n"
							  "\"layer1_material\" \"jkx/e11/glow\"\n"
							  "\"layer2_sprite\" \"1\"\n\"layer2_extent\" \"-5 0 3.4\"\n"
							  "\"layer2_color\" \"0.8 0.075 0.075 1\"\n\"layer2_material\" \"jkx/e11/glow\"\n}\n"
							  "entityDef e11_bolt_projectile\n{\n\"inherit\" \"projectile_blaster\"\n"
							  "\"spawnclass\" \"jkxBoltProjectile\"\n\"def_bolt\" \"bolt_e11\"\n"
							  "\"fx_fly\" \"\"\n\"model\" \"\"\n"
							  "\"mtr_light_shader\" \"lights/defaultPointLight\"\n\"light_radius\" \"96\"\n"
							  "\"light_color\" \"0.75 0.1 0.1\"\n"
							  "\"mins\" \"-1 -1 -1\"\n\"maxs\" \"1 1 1\"\n\"shield_reflectable\" \"1\"\n}\n";
	int		   written		= 0;
	for ( const char *image : images ) {
		assetReference_t reference;
		idList<byte>	 bytes;
		if ( !assets.Find( image, reference ) || !assets.Read( reference, bytes, 128u * 1024u ) ||
			 !PublishGeneratedFile( e11EffectOutputs[ written ], bytes.Ptr( ), bytes.Num( ) ) ) {
			break;
		}
		++written;
	}
	if ( written == 3 ) {
		const char *const texts[] = { materials, flash, definition };
		for ( const char *data : texts ) {
			if ( !PublishGeneratedFile( e11EffectOutputs[ written ], data, strlen( data ) ) ) {
				break;
			}
			++written;
		}
	}
	if ( written == 6 ) {
		common->Printf( "jkxQ3Convert: exported native E-11 bolt layers and muzzle flash\n" );
		return;
	}
	while ( written > 0 ) {
		if ( !fileSystem->RemoveFileChecked( e11EffectOutputs[ --written ] ) ) {
			common->Warning( "jkxQ3Convert: cannot remove failed E-11 effect output '%s'",
							 e11EffectOutputs[ written ] );
		}
	}
	common->Warning( "jkxQ3Convert: E-11 effect export failed" );
}

static void ExportJK2TurretAudio( const char *base ) {
	const idStr descriptor = "sound/turret_fire.sndshd";
	if ( fileSystem->ReadFile( descriptor, NULL ) >= 0 ) {
		return;
	}
	const char *const source[] = { "sound/weapons/blaster/fire.wav", "sound/weapons/emplaced/fire.wav" };
	const char *const output[] = { "sound/jk2/ceiling_turret_fire.wav", "sound/jk2/emplaced_fire.wav" };
	const char *const shader[] = { "ceiling_turret_fire", "emplaced_fire" };
	assetSet_t		  assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	idStr		  definition;
	uint64_t	  outputBudget = 2u * 1024u * 1024u;
	uint64_t	  workBudget   = bspSettings_t( ).maximumReferences;
	for ( int i = 0; i < int( sizeof( source ) / sizeof( source[ 0 ] ) ); ++i ) {
		assetReference_t reference;
		if ( !ResolveIcarusSound( assets, source[ i ], reference ) ||
			 !ExportResolvedSound( assets, reference, output[ i ], 1024u * 1024u, &outputBudget, &workBudget ) ) {
			break;
		}
		owned.Append( output[ i ] );
		definition += va( "%s\n{\n%s\n}\n", shader[ i ], output[ i ] );
	}
	if ( owned.Num( ) == int( sizeof( source ) / sizeof( source[ 0 ] ) ) &&
		 PublishGeneratedFile( descriptor, definition.c_str( ), definition.Length( ) ) ) {
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: failed to export JK2 turret firing sounds" );
}

// Local retail media for the classic Outcast HUD. See Raven's CG_RegisterGraphics.
static void ExportClassicDatapad( const char *base ) {
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	static const char *const ingame[] = { "WEAPON_SABER",
										  "WEAPON_BRYAR_PISTOL",
										  "WEAPON_BLASTER",
										  "WEAPON_DISRUPTOR",
										  "WEAPON_BOWCASTER",
										  "WEAPON_REPEATER",
										  "WEAPON_DEMP2",
										  "WEAPON_FLECHETTE",
										  "WEAPON_ROCKET_LAUNCHER",
										  "WEAPON_THERMAL",
										  "WEAPON_TRIP_MINE",
										  "WEAPON_DET_PACK",
										  "WEAPON_STUN_BATON",
										  "OBJECTIVES",
										  "OBJNONE",
										  "EMPTY_INV",
										  "NONE",
										  "ITEM_BINOCULARS",
										  "ITEM_BACTA",
										  "ITEM_LA_GOGGLES",
										  "ITEM_SECURITY_KEY",
										  "ITEM_GOODIE_KEY",
										  "NEURO_SAAV_DESC",
										  "BACTA_DESC",
										  "LA_GOGGLES_DESC",
										  "SECURITY_KEY_DP_DESC",
										  "GOODIE_KEY_DESC",
										  "SABER_DESC",
										  "BLASTER_PISTOL_DESC",
										  "BLASTER_RIFLE_DESC",
										  "DISRUPTOR_RIFLE_DESC",
										  "BOWCASTER_DESC",
										  "HEAVYREPEATER_DESC",
										  "DEMP2_DESC",
										  "FLECHETTE_DESC",
										  "MERR_SONN_DESC",
										  "THERMAL_DETONATOR_DESC",
										  "TRIP_MINE_DESC",
										  "DET_PACK_DESC",
										  "STUN_BATON_DESC",
										  "FORCE_HEAL_DESC",
										  "FORCE_SPEED_DESC",
										  "FORCE_PUSH_DESC",
										  "FORCE_PULL_DESC",
										  "FORCE_MIND_TRICK_DESC",
										  "FORCE_GRIP_DESC",
										  "FORCE_LIGHTNING_DESC",
										  "FORCE_JUMP_DESC",
										  "FORCE_SABER_OFFENSE_DESC",
										  "FORCE_SABER_DEFENSE_DESC",
										  "FORCE_SABER_THROW_DESC",
										  "HEAL2",
										  "SPEED2",
										  "PUSH2",
										  "PULL2",
										  "MINDTRICK2",
										  "GRIP2",
										  "LIGHTNING2",
										  "JUMP2",
										  "SABER_OFFENSE2",
										  "SABER_DEFENSE2",
										  "SABER_THROW2",
										  "FORCE_HEAL_LVL1_DESC",
										  "FORCE_HEAL_LVL2_DESC",
										  "FORCE_HEAL_LVL3_DESC",
										  "FORCE_SPEED_LVL1_DESC",
										  "FORCE_SPEED_LVL2_DESC",
										  "FORCE_SPEED_LVL3_DESC",
										  "FORCE_PUSH_LVL1_DESC",
										  "FORCE_PUSH_LVL2_DESC",
										  "FORCE_PUSH_LVL3_DESC",
										  "FORCE_PULL_LVL1_DESC",
										  "FORCE_PULL_LVL2_DESC",
										  "FORCE_PULL_LVL3_DESC",
										  "FORCE_MIND_TRICK_LVL1_DESC",
										  "FORCE_MIND_TRICK_LVL2_DESC",
										  "FORCE_MIND_TRICK_LVL3_DESC",
										  "FORCE_GRIP_LVL1_DESC",
										  "FORCE_GRIP_LVL2_DESC",
										  "FORCE_GRIP_LVL3_DESC",
										  "FORCE_LIGHTNING_LVL1_DESC",
										  "FORCE_LIGHTNING_LVL2_DESC",
										  "FORCE_LIGHTNING_LVL3_DESC",
										  "FORCE_JUMP_LVL1_DESC",
										  "FORCE_JUMP_LVL2_DESC",
										  "FORCE_JUMP_LVL3_DESC",
										  "FORCE_SABER_OFFENSE_LVL1_DESC",
										  "FORCE_SABER_OFFENSE_LVL2_DESC",
										  "FORCE_SABER_OFFENSE_LVL3_DESC",
										  "FORCE_SABER_DEFENSE_LVL1_DESC",
										  "FORCE_SABER_DEFENSE_LVL2_DESC",
										  "FORCE_SABER_DEFENSE_LVL3_DESC",
										  "FORCE_SABER_THROW_LVL1_DESC",
										  "FORCE_SABER_THROW_LVL2_DESC",
										  "FORCE_SABER_THROW_LVL3_DESC" };
	static const char *const menu0[]  = { "WEAPONS" };
	static const char *const menu1[]  = { "DP_MISSION", "INVENTORY", "DP_FORCE", "RESUME" };

	struct package_t {
		const char		  *path;
		const char *const *keys;
		int				   count;
	};

	const package_t packages[] = { { "strip/sp_ingame.sp", ingame, sizeof( ingame ) / sizeof( ingame[ 0 ] ) },
								   { "strip/menus0.sp", menu0, 1 },
								   { "strip/menus1.sp", menu1, 4 } };
	idStr			definition = "entityDef classic_datapad_text\n{\n";
	idStr			tables[ jk2ObjectiveLanguageCount ];
	for ( const package_t &package : packages ) {
		idList<jk2ObjectiveText_t> entries;
		entries.SetNum( package.count );
		if ( !ReadJK2ObjectiveText( assets, package.path, entries.Ptr( ), package.keys, package.count ) ) {
			common->Error( "Cannot parse datapad text from %s", package.path );
		}
		for ( int i = 0; i < package.count; ++i ) {
			const jk2ObjectiveText_t &entry = entries[ i ];
			if ( entry.texts[ 0 ].IsEmpty( ) ) {
				common->Error( "Missing datapad text %s in %s", package.keys[ i ], package.path );
			}
			definition += va( "\"%s\" \"#str_%d\"\n", package.keys[ i ], entry.stringId );
			for ( int language = 0; language < jk2ObjectiveLanguageCount; ++language ) {
				if ( !entry.texts[ language ].IsEmpty( ) ) {
					AppendJK2ObjectiveString( tables[ language ], entry.stringId, entry.texts[ language ] );
				}
			}
		}
	}
	static const char *const icons[] = {
		"cursor1",			 "dp_arrow_l",			"dp_arrow_lon",		   "dp_arrow_r",
		"dp_arrow_ron",		 "static_gold",			"static_green",		   "static4",
		"datapad2",			 "background",			"background_i",		   "background_f",
		"prong_off",		 "prong_on_w",			"prong_on_i",		   "prong_on_f",
		"i_icon_zoom",		 "i_icon_bacta",		"i_icon_goggles",	   "i_icon_security_key",
		"i_icon_goodie_key", "f_icon_heal",			"f_icon_speed",		   "f_icon_push",
		"f_icon_pull",		 "f_icon_telepathy",	"f_icon_grip",		   "f_icon_l1",
		"f_icon_levitation", "f_icon_saber_attack", "f_icon_saber_defend", "f_icon_saber_throw" };
	for ( const char *icon : icons ) {
		const char *directory =
			( idStr::Cmpn( icon, "dp_arrow_", 9 ) == 0 || idStr::Cmp( icon, "cursor1" ) == 0 ) ? "menus" : "hud";
		const char		*extension = idStr::Cmpn( icon, "static", 6 ) == 0 ? "jpg" : "tga";
		const idStr		 member	   = va( "gfx/%s/%s.%s", directory, icon, extension );
		const idStr		 dest	   = va( "textures/jk2/datapad/%s.%s", icon, extension );
		assetReference_t ref;
		idList<byte>	 bytes;
		if ( !assets.Find( member, ref ) || !assets.Read( ref, bytes, 8u * 1024u * 1024u ) ||
			 !PublishGeneratedFile( dest, bytes.Ptr( ), bytes.Num( ) ) ) {
			common->Error( "Cannot export datapad image %s", member.c_str( ) );
		}
	}
	for ( int language = 0; language < jk2ObjectiveLanguageCount; ++language ) {
		const idStr table = idStr( "{\n" ) + tables[ language ] + "}\n";
		if ( !PublishGeneratedFile( va( "strings/%s_datapad.lang", jk2ObjectiveLanguages[ language ].language ),
									table.c_str( ), table.Length( ) ) ) {
			common->Error( "Cannot export datapad language %s", jk2ObjectiveLanguages[ language ].language );
		}
	}
	definition += "}\n";
	if ( !PublishGeneratedFile( "def/classic_datapad_text.def", definition.c_str( ), definition.Length( ) ) ) {
		common->Error( "Cannot export datapad declarations" );
	}
	common->Printf( "Exported classic datapad text and icons\n" );
}

static void ExportClassicHud( const char *base ) {
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	static const char *const sources[] = {
		"gfx/hud/atst_health_frame.tga",
		"gfx/hud/hudleft.tga",
		"gfx/hud/hudrightframe.tga",
		"gfx/hud/hudleft_innerframe.tga",
		"gfx/hud/hudright_innerframe.tga",
		"gfx/hud/armor1.tga",
		"gfx/hud/armor2.tga",
		"gfx/hud/health.tga",
		"gfx/hud/health_tic.tga",
		"gfx/hud/message_off.tga",
		"gfx/hud/message_on.tga",

		"gfx/hud/static5.jpg",
		"gfx/hud/static8.jpg",
		"gfx/hud/static9.jpg",
		"gfx/hud/saber_stylesfast.jpg",
		"gfx/hud/saber_stylesmed.jpg",
		"gfx/hud/saber_stylesstrong.jpg",
		"gfx/hud/ammo_tick1-l.tga",
		"gfx/hud/ammo_tick1-r.tga",
		"gfx/hud/force_tick1.tga",
		"gfx/hud/ammo_tick2-l.tga",
		"gfx/hud/ammo_tick2-r.tga",
		"gfx/hud/force_tick2.tga",
		"gfx/hud/ammo_tick3-l.tga",
		"gfx/hud/ammo_tick3-r.tga",
		"gfx/hud/force_tick3.tga",
		"gfx/hud/ammo_tick4-l.tga",
		"gfx/hud/ammo_tick4-r.tga",
		"gfx/hud/force_tick4.tga",
		"gfx/hud/ammo_tick5-l.tga",
		"gfx/hud/ammo_tick5-r.tga",
		"gfx/hud/force_tick5.tga",
		"gfx/hud/ammo_tick6-l.tga",
		"gfx/hud/ammo_tick6-r.tga",
		"gfx/hud/force_tick6.tga",
		"gfx/hud/ammo_tick7-l.tga",
		"gfx/hud/ammo_tick7-r.tga",
		"gfx/hud/force_tick7.tga",
		"gfx/2d/numbers/t_zero.tga",
		"gfx/2d/numbers/t_one.tga",
		"gfx/2d/numbers/t_two.tga",
		"gfx/2d/numbers/t_three.tga",
		"gfx/2d/numbers/t_four.tga",
		"gfx/2d/numbers/t_five.tga",
		"gfx/2d/numbers/t_six.tga",
		"gfx/2d/numbers/t_seven.tga",
		"gfx/2d/numbers/t_eight.tga",
		"gfx/2d/numbers/t_nine.tga",
		"gfx/2d/battery.tga",
		"gfx/hud/f_icon_heal.tga",
		"gfx/hud/f_icon_speed.tga",
		"gfx/hud/f_icon_push.tga",
		"gfx/hud/f_icon_pull.tga",
		"gfx/hud/f_icon_telepathy.tga",
		"gfx/hud/f_icon_grip.tga",
		"gfx/hud/f_icon_l1.tga",
	};
	for ( const char *source : sources ) {
		idStr output = "textures/jk2/classic/";
		idStr leaf;
		idStr( source ).ExtractFileName( leaf );
		leaf.Replace( "-", "_" );
		output += leaf;
		if ( fileSystem->ReadFile( output, NULL ) > 0 ) {
			continue;
		}
		assetReference_t reference;
		idList<byte>	 bytes;
		if ( !assets.Find( source, reference ) || !assets.Read( reference, bytes, 4u * 1024u * 1024u ) ||
			 !PublishGeneratedFile( output, bytes.Ptr( ), bytes.Num( ) ) ) {
			common->Error( "jkxQ3Convert: failed to export classic HUD image %s", source );
		}
	}
}

static void ExportJK2LightAmpGoggles( const char *base ) {
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	const char *const optics[] = { "lagoggleswindow.jpg", "amp_mask.tga",	"binmask.tga",
								   "cropcircle2.tga",	  "cropcircle.tga", "scanline.jpg" };
	for ( const char *image : optics ) {
		const idStr output = idStr( "textures/jk2/goggles/" ) + image;
		if ( fileSystem->ReadFile( output, NULL ) >= 0 ) {
			continue;
		}
		assetReference_t reference;
		idList<byte>	 bytes;
		const char		*directory = idStr::Icmp( image, "scanline.jpg" ) == 0 ? "gfx/misc/" : "gfx/2d/";
		if ( !assets.Find( idStr( directory ) + image, reference ) ||
			 !assets.Read( reference, bytes, 4u * 1024u * 1024u ) ||
			 !PublishGeneratedFile( output, bytes.Ptr( ), bytes.Num( ) ) ) {
			common->Warning( "jkxQ3Convert: failed to export light amp optics %s", image );
			return;
		}
	}

	const idStr descriptor = "def/light_amp_goggles.def";
	if ( fileSystem->ReadFile( descriptor, NULL ) >= 0 ) {
		return;
	}
	idList<idStr> owned;
	if ( !ExportStaticMd3( base, "models/items/binoculars.md3", "light_amp_goggles", &owned ) ) {
		return;
	}
	const char definition[] = "entityDef light_amp_goggles\n{\n\"spawnclass\" \"idItem\"\n"
							  "\"model\" \"models/jk2/light_amp_goggles.lwo\"\n\"inv_name\" \"#str_981128\"\n"
							  "\"inv_carry\" \"1\"\n\"respawn\" \"0\"\n\"triggerbounds\" \"8 8 8\"\n"
							  "\"mins\" \"-8 -8 0\"\n\"maxs\" \"8 8 16\"\n}\n";
	if ( !PublishGeneratedFile( descriptor, definition, sizeof( definition ) - 1 ) ) {
		for ( int i = 0; i < owned.Num( ); ++i ) {
			fileSystem->RemoveFileChecked( owned[ i ] );
		}
		common->Warning( "jkxQ3Convert: failed to publish JK2 light amp goggles" );
	}
}

static void ExportJK2TurretEffects( const char *base ) {
	const char *const outputs[] = { "textures/jk2/turret_bolt_core.tga", "textures/jk2/turret_bolt_glow.jpg",
									"materials/jk2/turret_effects.mtr", "def/turret_effects.def" };
	for ( const char *path : outputs ) {
		if ( fileSystem->ReadFile( path, NULL ) >= 0 ||
			 fileSystem->ReadFile( idStr( path ) + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: turret effect output already exists: %s", path );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	const char *const images[] = { "gfx/effects/bryar_blob.tga", "gfx/effects/whiteglow.jpg" };
	const char		  materials[] = "jkx/turret/core\n{\ntranslucent\nnoShadows\ntwoSided\n"
									"{\nblend blend\nmap textures/jk2/turret_bolt_core.tga\nclamp\ncolored\n}\n}\n"
									"jkx/turret/glow\n{\ntranslucent\nnoShadows\ntwoSided\n"
									"{\nblend add\nmap textures/jk2/turret_bolt_glow.jpg\nclamp\ncolored\n}\n}\n";
	// Retail misc_turret fires WP_BLASTER. Only the mounted gun needs its own bolt art.
	const char definition[] = "entityDef bolt_emplaced\n{\n\"layers\" \"3\"\n"
							  "\"layer0_extent\" \"225 -225 4\"\n\"layer0_color\" \"1 1 1 1\"\n"
							  "\"layer0_material\" \"jkx/turret/core\"\n"
							  "\"layer1_extent\" \"225 -225 6\"\n\"layer1_color\" \"0.9 0.7 0.1 1\"\n"
							  "\"layer1_material\" \"jkx/turret/glow\"\n"
							  "\"layer2_sprite\" \"1\"\n\"layer2_extent\" \"0 0 2.8\"\n"
							  "\"layer2_color\" \"0.9 0.7 0.1 1\"\n\"layer2_material\" \"jkx/turret/glow\"\n}\n"
							  "entityDef emplaced_retail_projectile\n{\n\"inherit\" \"emplaced_projectile\"\n"
							  "\"spawnclass\" \"jkxBoltProjectile\"\n\"def_bolt\" \"bolt_emplaced\"\n\"model\" \"\"\n"
							  "\"mtr_light_shader\" \"lights/defaultPointLight\"\n\"light_radius\" \"96\"\n"
							  "\"light_color\" \"0.9 0.7 0.1\"\n}\n"
							  "entityDef ceiling_retail_projectile\n{\n\"inherit\" \"e11_bolt_projectile\"\n}\n";
	int written = 0;
	for ( const char *image : images ) {
		assetReference_t reference;
		idList<byte>	 bytes;
		if ( !assets.Find( image, reference ) || !assets.Read( reference, bytes, 128u * 1024u ) ||
			 !PublishGeneratedFile( outputs[ written ], bytes.Ptr( ), bytes.Num( ) ) ) {
			break;
		}
		++written;
	}
	if ( written == 2 && PublishGeneratedFile( outputs[ written ], materials, sizeof( materials ) - 1 ) ) {
		++written;
	}
	if ( written == 3 && PublishGeneratedFile( outputs[ written ], definition, sizeof( definition ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported retail mounted and ceiling turret bolt profiles\n" );
		return;
	}
	while ( written > 0 ) {
		if ( !fileSystem->RemoveFileChecked( outputs[ --written ] ) ) {
			common->Warning( "jkxQ3Convert: cannot remove failed turret effect output '%s'", outputs[ written ] );
		}
	}
	common->Warning( "jkxQ3Convert: turret effect export failed" );
}

static void ExportJK2DirectionalSaber( const char *base ) {
	const idStr descriptor = "def/saber_directions.def";
	if ( fileSystem->ReadFile( "def/kyle_presentation.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-kyle-presentation before the directional saber clips" );
		return;
	}
	if ( fileSystem->ReadFile( descriptor, NULL ) >= 0 || fileSystem->ReadFile( descriptor + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: directional saber bundle already exists" );
		return;
	}
	// These are the retail fast-stance sequences in _humanoid/animation.cfg.
	const char *const clips[]	 = { "BOTH_A1_BL_TR", "BOTH_A1_BR_TL", "BOTH_A1_TL_BR", "BOTH_A1_TR_BL",
									 "BOTH_A1_T__B_", "BOTH_A1__L__R", "BOTH_A1__R__L", "BOTH_P1_S1_T_" };
	const char *const mesh		 = "models/players/kyle/model.glm";
	const char *const skeleton	 = "models/players/_humanoid/_humanoid.gla";
	idStr			  definition = "model kyle_saber_directional_model\n{\ninherit kyle_gameplay_model\n";
	idList<idStr>	  owned;
	bool			  success = true;
	for ( const char *clip : clips ) {
		idStr stem = idStr( "saber_" ) + clip;
		stem.ToLower( );
		const int before = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, stem, NULL, clip, NULL, 0.0f, false, &owned );
		if ( owned.Num( ) != before + 1 ) {
			success = false;
			break;
		}
		definition += va( "anim %s models/jk2/%s.md5anim\n", clip, stem.c_str( ) );
	}
	definition += "}\n";
	if ( success && PublishGeneratedFile( descriptor, definition.c_str( ), definition.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported seven authored JK2 fast directional saber clips and the top parry\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: directional saber export failed; incomplete owned outputs removed" );
}

// Read the same native joint-relative transforms used by the qualified authored
// saber handoff. Tags remain source data and never become synthetic hilt clips.
static bool ReadJK2SaberTag( assetSet_t &assets, const char *modelPath, const char *tagName, idStr &jointName,
							 ravenRigidTag_t &tag, bool useDefault = false ) {
	assetReference_t	  reference;
	idList<unsigned char> modelBytes;
	idList<unsigned char> skeletonBytes;
	glmView_t			  model;
	glaView_t			  skeleton;
	if ( !assets.Find( modelPath, reference ) || !assets.Read( reference, modelBytes, 16u * 1024u * 1024u ) ) {
		return false;
	}
	if ( useDefault ) {
		if ( !skeleton.OpenDefault( ) ) {
			return false;
		}
	} else if ( !assets.Find( "models/players/_humanoid/_humanoid.gla", reference ) ||
				!assets.Read( reference, skeletonBytes, 16u * 1024u * 1024u ) ||
				!skeleton.Open( skeletonBytes.Ptr( ), skeletonBytes.Num( ) ) ) {
		return false;
	}
	if ( !model.Open( modelBytes.Ptr( ), modelBytes.Num( ), skeleton ) ) {
		return false;
	}
	bool found = false;
	for ( int i = 0; i < model.SurfaceCount( ); ++i ) {
		glmSurface_t surface;
		if ( !model.ReadSurface( i, surface ) ) {
			return false;
		}
		if ( idStr::Icmp( surface.name, tagName ) != 0 ) {
			continue;
		}
		glaBone_t bone;
		if ( found || !ReadRavenRigidTag( model, skeleton, i, tag ) || !skeleton.ReadBone( tag.bone, bone ) ||
			 strchr( bone.name, '"' ) != NULL || strchr( bone.name, '\\' ) != NULL ) {
			return false;
		}
		jointName = bone.name;
		found	  = true;
	}
	return found;
}

static void AppendJK2SaberTag( idStr &declaration, const char *prefix, const idStr &joint,
							   const ravenRigidTag_t &tag ) {
	declaration +=
		va( "\"%s_joint\" \"%s\"\n\"%s_origin\" \"%.9g %.9g %.9g\"\n"
			"\"%s_axis\" \"%.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g\"\n",
			prefix, joint.c_str( ), prefix, tag.origin[ 0 ], tag.origin[ 1 ], tag.origin[ 2 ], prefix,
			tag.axis[ 0 ][ 0 ], tag.axis[ 0 ][ 1 ], tag.axis[ 0 ][ 2 ], tag.axis[ 1 ][ 0 ], tag.axis[ 1 ][ 1 ],
			tag.axis[ 1 ][ 2 ], tag.axis[ 2 ][ 0 ], tag.axis[ 2 ][ 1 ], tag.axis[ 2 ][ 2 ] );
}

static void ExportJK2WeaponPresentation( const char *base ) {
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}

	struct image_t {
		const char *source;
		const char *output;
	};

	const image_t images[] = { { "gfx/effects/bryarfrontflash.jpg", "charge_bryar.jpg" },
							   { "gfx/effects/greenfrontflash.jpg", "charge_bowcaster.jpg" },
							   { "gfx/misc/lightningflash.jpg", "charge_demp2.jpg" },
							   { "gfx/hud/w_icon_blaster.tga", "e11_icon.tga" },
							   { "gfx/hud/w_icon_lightsaber.tga", "saber_icon.tga" },
							   { "gfx/hud/w_icon_stunbaton.tga", "baton_icon.tga" },
							   { "gfx/damage/burnmark3.tga", "impact_burn.tga" },
							   { "gfx/damage/rivetmark.tga", "impact_rivet.tga" } };
	for ( const image_t &image : images ) {
		const idStr output = idStr( "textures/jk2/" ) + image.output;
		if ( fileSystem->ReadFile( output, NULL ) > 0 ) {
			continue;
		}
		assetReference_t reference;
		idList<byte>	 bytes;
		if ( !assets.Find( image.source, reference ) || !assets.Read( reference, bytes, 1024u * 1024u ) ||
			 !PublishGeneratedFile( output, bytes.Ptr( ), bytes.Num( ) ) ) {
			common->Warning( "jkxQ3Convert: weapon presentation image failed '%s'", image.source );
			return;
		}
	}
	const char *output = "materials/jk2/weapon_presentation.mtr";
	if ( fileSystem->ReadFile( output, NULL ) < 0 ) {
		idStr			  materials;
		const char *const charges[] = { "bryar", "bowcaster", "demp2" };
		for ( const char *charge : charges ) {
			materials += va( "jkx/charge/%s\n{\ntranslucent\nnoShadows\nnoImpact\n{\nblend add\n"
							 "map textures/jk2/charge_%s.jpg\ncolored\n}\n}\n",
							 charge, charge );
		}
		const char *const marks[] = { "burn", "rivet" };
		for ( const char *mark : marks ) {
			materials += va( "jkx/impact/%s\n{\nDECAL_MACRO\n{\nblend blend\n"
							 "map textures/jk2/impact_%s.tga\n}\n}\n",
							 mark, mark );
		}
		if ( !PublishGeneratedFile( output, materials.c_str( ), materials.Length( ) ) ) {
			common->Warning( "jkxQ3Convert: weapon presentation materials could not be written" );
			return;
		}
	}
	common->Printf( "jkxQ3Convert: exported JK2 charge, impact and weapon icon media\n" );
}

static void ExportJK2SaberContacts( const char *base ) {
	const idStr output = "sound/saber_contacts.sndshd";
	if ( !RefreshFileSlotAvailable( output ) ) {
		common->Warning( "jkxQ3Convert: JK2 saber contact sound bundle already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	const char *const names[] = { "saberhit", "saberhitwall" };
	idList<idStr>	  owned;
	idStr			  sounds;
	uint64_t		  outputBudget = 2u * 1024u * 1024u;
	uint64_t		  workBudget   = bspSettings_t( ).maximumReferences;
	bool			  success	   = true;
	for ( const char *name : names ) {
		sounds += va( "%s\n{\n", name );
		for ( int i = 1; success && i <= 3; ++i ) {
			const idStr		 source = va( "sound/weapons/saber/%s%d.wav", name, i );
			const idStr		 sample = va( "sound/jk2/%s%d.wav", name, i );
			assetReference_t reference;
			success = RefreshFileSlotAvailable( sample ) && ResolveIcarusSound( assets, source, reference ) &&
					  ExportResolvedSound( assets, reference, sample, 512u * 1024u, &outputBudget, &workBudget );
			if ( success ) {
				owned.Append( sample );
				sounds += sample + "\n";
			}
		}
		sounds += "}\n";
	}
	if ( success && PublishGeneratedFile( output, sounds.c_str( ), sounds.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported six JK2 saber contact sounds\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFile( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: could not export JK2 saber contact sounds" );
}

static bool ReadDuelistDefinition( assetSet_t &assets, const char *actor, idDict &definition ) {
	assetReference_t	  reference;
	idList<unsigned char> bytes;
	if ( !assets.Find( "ext_data/npcs.cfg", reference ) || !assets.Read( reference, bytes, 512u * 1024u ) ) {
		return false;
	}
	bytes.Append( 0 );
	idLexer lexer;
	lexer.SetFlags( LEXFL_NOERRORS | LEXFL_NOWARNINGS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS );
	if ( !lexer.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, "ext_data/npcs.cfg" ) ) {
		return false;
	}
	idToken name;
	while ( lexer.ReadToken( &name ) && lexer.ExpectTokenString( "{" ) ) {
		if ( name.Icmp( actor ) != 0 ) {
			if ( !lexer.SkipBracedSection( false ) ) {
				return false;
			}
			continue;
		}
		idToken key;
		while ( lexer.ReadToken( &key ) && key != "}" ) {
			idToken value;
			if ( !lexer.ReadTokenOnLine( &value ) ) {
				return false;
			}
			definition.Set( key, value );
		}
		return key == "}" && !lexer.HadError( ) && definition.GetInt( "health" ) > 0;
	}
	return false;
}

static void ExportJK2Duelist( const char *base, const char *actor, bool definitionOnly ) {
	const bool luke	  = idStr::Icmp( actor, "luke" ) == 0;
	const bool tavion = idStr::Icmp( actor, "tavion" ) == 0;
	const bool desann = idStr::Icmp( actor, "desann" ) == 0;
	assetSet_t assets;
	idDict	   npc;
	if ( !OpenSources( base, assets ) || !ReadDuelistDefinition( assets, actor, npc ) ) {
		common->Warning( "jkxQ3Convert: missing retail NPC definition for %s", actor );
		return;
	}
	const bool		reborn	  = idStr::Icmp( npc.GetString( "class" ), "reborn" ) == 0;
	const char	   *rank	  = npc.GetString( "rank", "civilian" );
	const bool		acrobat	  = idStr::Icmp( rank, "crewman" ) == 0;
	const bool		forceUser = idStr::Icmp( rank, "ensign" ) == 0;
	const bool		fencer	  = idStr::Icmp( rank, "ltjg" ) == 0;
	const bool		boss	  = idStr::Icmp( rank, "lt" ) == 0;
	const idStr		modelDir  = idStr( "models/players/" ) + npc.GetString( "playerModel" );
	const idStr		stem	 = idStr( "" ) + actor;
	const idStr		model	  = modelDir + "/model.glm";
	const idStr		skin	  = modelDir + "/model_" + npc.GetString( "customSkin", "default" ) + ".skin";
	const char	   *skeleton  = "models/players/_humanoid/_humanoid.gla";
	idStr			joint;
	ravenRigidTag_t hand;
	if ( !ReadJK2SaberTag( assets, model.c_str( ), "*r_hand", joint, hand ) ) {
		common->Warning( "jkxQ3Convert: missing the retail saber hand tag for %s", actor );
		return;
	}
	idList<idStr> owned;
	const idStr	  meshStem = idStr( "models/jk2/" ) + actor;
	if ( definitionOnly ) {
		if ( fileSystem->ReadFile( meshStem + ".md5mesh", NULL ) <= 0 ||
			 fileSystem->ReadFile( meshStem + ".q3anims", NULL ) <= 0 ) {
			common->Warning( "jkxQ3Convert: missing skeletal bundle for %s", actor );
			return;
		}
	} else {
		ExportSkeletal( base, model.c_str( ), skeleton, stem.c_str( ), NULL, NULL, skin.c_str( ), 0.0f, false, &owned,
						NULL, NULL, NULL, 1, false, NULL, true );
		if ( owned.Num( ) == 0 ) {
			return;
		}
	}

	struct gait_t {
		const char *alias;
		const char *clip;
		float		speed;
	};

	const gait_t		gaits[] = { { "idle", "BOTH_SABERFAST_STANCE", 0.0f },
									{ "walk", "BOTH_WALK2", npc.GetFloat( "walkSpeed" ) },
									{ "run", "BOTH_RUN2", npc.GetFloat( "runSpeed" ) },
									{ "pain", "BOTH_PAIN1", 0.0f },
									{ "death", "BOTH_DEATH1", 0.0f } };
	idStr				definition =
		va( "model %s_model\n{\nmesh models/jk2/%s.md5mesh\noffset ( 0 0 24 )\n", stem.c_str( ), stem.c_str( ) );
	AppendJK2ActorChannels( definition, true );
	bool success = true;
	for ( const gait_t &gait : gaits ) {
		const idStr clipStem = stem + "_" + gait.alias;
		if ( definitionOnly ) {
			if ( fileSystem->ReadFile( meshStem + "_" + gait.alias + ".md5anim", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: missing %s gait on %s", gait.alias, actor );
				return;
			}
		} else {
			const int before = owned.Num( );
			ExportSkeletal( base, model.c_str( ), skeleton, clipStem.c_str( ), NULL, gait.clip, NULL, gait.speed, false,
							&owned, NULL, NULL, NULL, 1, false, NULL, true );
			if ( before == owned.Num( ) ) {
				success = false;
				break;
			}
		}
		definition += va( "anim %s models/jk2/%s.md5anim\n", gait.alias, clipStem.c_str( ) );
	}
	definition += va( "}\nentityDef %s\n{\n\"inherit\" \"humanoid_death\"\n"
					  "\"spawnclass\" \"jkxJedi\"\n\"model\" \"%s_model\"\n"
					  "\"health\" \"%d\"\n\"team\" \"%d\"\n\"turn_rate\" \"%d\"\n"
					  "\"saber_style\" \"%d\"\n\"saber_butterfly\" \"%d\"\n"
					  "\"saber_tint\" \"%s\"\n\"def_saber_damage\" \"damage_%s_saber\"\n",
					  stem.c_str( ), stem.c_str( ), npc.GetInt( "health" ), luke ? 0 : 1, npc.GetInt( "yawSpeed" ),
					  luke || boss ? 0 : ( tavion ? 5 : ( desann ? 4 : ( acrobat || forceUser ? 2 : 1 ) ) ),
					  tavion ? 1 : 0, luke ? "0.25 1 0.25" : "1 0.25 0.20", actor );
	definition += va( "\"npc_rank\" \"%s\"\n", rank );
	// NPC_ParseParms initializes evasion to three and ignores out-of-range entries.
	const int evasion = npc.GetInt( "evasion", "3" );
	definition += va( "\"evasion\" \"%d\"\n", evasion >= 1 && evasion <= 5 ? evasion : 3 );
	definition += va( "\"voice_profile\" \"%s\"\n", npc.GetString( "snd", actor ) );
	definition += va( "\"aggression\" \"%d\"\n", npc.GetInt( "aggression", "3" ) );
	const bool seniorRank = boss || idStr::Icmp( rank, "ltcomm" ) == 0 || idStr::Icmp( rank, "commander" ) == 0 ||
							idStr::Icmp( rank, "captain" ) == 0;
	definition += va( "\"hard_defense_think_msec\" \"%d\"\n", seniorRank ? 50 : 100 );
	int chanceScale = 5;
	if ( desann ) {
		chanceScale = 1;
		definition += "\"aggression_min\" \"5\"\n\"aggression_max\" \"20\"\n";
	} else if ( idStr::Icmp( rank, "ensign" ) == 0 ) {
		chanceScale = 2;
	} else if ( idStr::Icmp( rank, "civilian" ) == 0 || idStr::Icmp( rank, "crewman" ) == 0 ) {
		chanceScale = 0;
	}
	definition += va( "\"force_attack_chance_scale\" \"%d\"\n", chanceScale );
	const int	width	   = npc.GetInt( "width", "16" );
	const int	height	   = npc.GetInt( "height", "64" );
	const char *navigation = width > 16 || height > 80 ? "aas48" : "aas32";
	definition += va( "\"fov\" \"%d\"\n\"use_aas\" \"%s\"\n\"mins\" \"%d %d 0\"\n\"maxs\" \"%d %d %d\"\n",
					  npc.GetInt( "hfov", "160" ), navigation, -width, -width, width, width, height );
	definition += "\"melee_range\" \"76\"\n"
				  "\"attackRange\" \"0 76\"\n\"tactical_rush\" \"1\"\n\"eye_height\" \"54\"\n"
				  "\"saber_equipped\" \"1\"\n\"snd_swing\" \"saber_swing\"\n"
				  "\"snd_saber_block\" \"saber_block\"\n\"snd_saber_on\" \"saber_on\"\n";
	if ( reborn ) {
		// Outcast WP_InitForcePowers and Jedi_AdjustSaberAnimLevel distinguish these ranks.
		definition += "\"health_per_skill\" \"0\"\n";
		definition += va( "\"force_jump_level\" \"%d\"\n\"force_speed_level\" \"%d\"\n",
						  fencer ? 0 : ( boss || acrobat ? 2 : 1 ), boss ? 2 : 1 );
		definition += va( "\"saber_defense\" \"%d\"\n\"saber_offense\" \"%d\"\n", boss || fencer ? 3 : 1,
						  boss ? 3 : ( fencer ? 2 : 1 ) );
		if ( boss || fencer || forceUser ) {
			definition += "\"force_push_level\" \"2\"\n";
		}
		if ( boss || fencer ) {
			definition += "\"force_saber_throw_level\" \"2\"\n";
		}
		if ( boss || forceUser ) {
			definition += "\"force_pull_level\" \"1\"\n";
		}
		if ( boss ) {
			definition += "\"force_grip_level\" \"2\"\n";
		}
	} else {
		definition += "\"force_push_level\" \"3\"\n\"force_speed_level\" \"3\"\n"
					  "\"force_saber_throw_level\" \"3\"\n\"force_jump_level\" \"3\"\n";
		definition += va( "\"force_pull_level\" \"%d\"\n", tavion ? 2 : 3 );
	}
	if ( tavion ) {
		definition += "\"force_grip_level\" \"2\"\n\"force_lightning_level\" \"2\"\n";
	} else if ( desann ) {
		definition += "\"force_grip_level\" \"3\"\n\"force_lightning_level\" \"3\"\n";
	}
	definition += va( "\"saber_hand\" \"%s\"\n", joint.c_str( ) );
	definition += va( "\"saber_hand_origin\" \"%.9g %.9g %.9g\"\n", double( hand.origin[ 0 ] ),
					  double( hand.origin[ 1 ] ), double( hand.origin[ 2 ] ) );
	definition += "\"saber_hand_axis\" \"";
	for ( int row = 0; row < 3; ++row ) {
		definition += va( "%s%.9g %.9g %.9g", row == 0 ? "" : " ", double( hand.axis[ row ][ 0 ] ),
						  double( hand.axis[ row ][ 1 ] ), double( hand.axis[ row ][ 2 ] ) );
	}
	definition += va( "\"\n}\nentityDef damage_%s_saber\n{\n\"damage\" \"30\"\n\"saber_melee\" \"1\"\n}\n", actor );
	if ( tavion ) {
		definition += "entityDef player_pit\n{\n\"inherit\" \"player_kyle_saber\"\n"
					  "\"weapon_bits\" \"4\"\n\"current_weapon\" \"2\"\n"
					  "\"saber_offense\" \"3\"\n\"saber_defense\" \"3\"\n"
					  // Outcast WP_InitForcePowers player defaults for a standalone map.
					  "\"force_energy\" \"100\"\n\"force_jump_level\" \"2\"\n"
					  "\"saber_throw\" \"2\"\n\"force_heal_level\" \"2\"\n"
					  "\"force_push_level\" \"1\"\n\"force_pull_level\" \"1\"\n"
					  "\"force_speed_level\" \"2\"\n\"force_mindtrick_level\" \"2\"\n"
					  "\"force_grip_level\" \"2\"\n\"force_lightning_level\" \"1\"\n}\n";
	}
	const idStr output = idStr( "def/" ) + stem + ".def";
	if ( success && PublishGeneratedFile( output.c_str( ), definition.c_str( ), definition.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported %s and the retail attack library\n", actor );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ].c_str( ) );
	}
	common->Warning( "jkxQ3Convert: %s export failed", actor );
}

static void ExportJK2PlayerSaber( const char *base ) {
	const idStr output		 = "def/player_saber.def";
	const idStr soundsPath	 = "sound/player_saber.sndshd";
	const idStr materialPath = "materials/jk2/saber_blade.mtr";
	const char *hilt		 = "models/weapons2/saber/saber_w.glm";
	const char *mesh		 = "models/jk2/saber_hilt.md5mesh";
	const idStr paths[]		 = { output, soundsPath, materialPath, idStr( mesh ) };
	for ( const idStr &path : paths ) {
		if ( fileSystem->ReadFile( path, NULL ) >= 0 || fileSystem->ReadFile( path + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: player saber output already exists: %s", path.c_str( ) );
			return;
		}
	}
	if ( fileSystem->ReadFile( "def/saber_styles.def", NULL ) <= 0 ||
		 fileSystem->ReadFile( "def/kyle_presentation.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: player saber requires the Kyle presentation, directional and style bundles" );
		return;
	}
	const idStr presentationOutputs[] = {
		"sound/jk2/saber_swing.wav",		"sound/jk2/saber_block.wav",		 "sound/jk2/saber_on.wav",
		"sound/jk2/saber_off.wav",			"sound/jk2/saber_hum.wav",			 "textures/jk2/saber_blue_core.jpg",
		"textures/jk2/saber_blue_glow.jpg", "textures/jk2/saber_green_core.jpg", "textures/jk2/saber_green_glow.jpg",
		"textures/jk2/saber_red_core.jpg",	"textures/jk2/saber_red_glow.jpg" };
	for ( const idStr &path : presentationOutputs ) {
		if ( !RefreshFileSlotAvailable( path ) ) {
			common->Warning( "jkxQ3Convert: player saber presentation output already exists: %s", path.c_str( ) );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idStr			handJoint;
	idStr			flashJoint;
	ravenRigidTag_t hand;
	ravenRigidTag_t flash;
	if ( !ReadJK2SaberTag( assets, "models/players/kyle/model.glm", "*r_hand", handJoint, hand ) ||
		 !ReadJK2SaberTag( assets, hilt, "*flash", flashJoint, flash, true ) ) {
		common->Warning( "jkxQ3Convert: missing or invalid retail saber attachment tags" );
		return;
	}
	idList<idStr> owned;
	ExportSkeletal( base, hilt, "*default", "saber_hilt", NULL, NULL, "-", 0.0f, false, &owned );
	bool			  success = owned.Num( ) > 0;
	idStr			  sounds;
	const char *const names[]	   = { "swing", "block", "on", "off", "hum" };
	const char *const cues[]	   = { "saberhup1", "saberblock1", "saberon", "saberoff", "saberhum1" };
	uint64_t		  outputBudget = 2u * 1024u * 1024u;
	uint64_t		  workBudget   = bspSettings_t( ).maximumReferences;
	for ( int i = 0; success && i < 5; ++i ) {
		const idStr		 source = va( "sound/weapons/saber/%s.wav", cues[ i ] );
		const idStr		 sample = va( "sound/jk2/saber_%s.wav", names[ i ] );
		assetReference_t reference;
		success = ResolveIcarusSound( assets, source.c_str( ), reference ) &&
				  ExportResolvedSound( assets, reference, sample, 512u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			owned.Append( sample );
			sounds += va( "saber_%s\n{\n%s%s\n}\n", names[ i ], i == 4 ? "looping\n" : "", sample.c_str( ) );
		}
	}
	if ( success ) {
		success = PublishGeneratedFile( soundsPath, sounds.c_str( ), sounds.Length( ) );
		if ( success ) {
			owned.Append( soundsPath );
		}
	}
	idStr			  bladeMaterials;
	const char *const colors[] = { "blue", "green", "red" };
	const char *const layers[] = { "core", "glow" };
	for ( int color = 0; success && color < 3; ++color ) {
		for ( int layer = 0; success && layer < 2; ++layer ) {
			const idStr sourceName =
				va( "gfx/effects/sabers/%s_%s.jpg", colors[ color ], layer == 0 ? "line" : "glow2" );
			const idStr			  target = va( "textures/jk2/saber_%s_%s.jpg", colors[ color ], layers[ layer ] );
			assetReference_t reference;
			idList<unsigned char> bytes;
			success = assets.Find( sourceName, reference ) && assets.Read( reference, bytes, 512u * 1024u ) &&
					  PublishGeneratedFile( target, bytes.Ptr( ), bytes.Num( ) );
			if ( success ) {
				owned.Append( target );
				bladeMaterials += va( "jkx/saber/%s_%s\n{\ntranslucent\nnoShadows\ntwoSided\n"
									  "{\nblend add\nclamp\nmap %s\ncolored\n}\n}\n",
									  colors[ color ], layers[ layer ], target.c_str( ) );
			}
		}
	}
	if ( success ) {
		success = PublishGeneratedFile( materialPath, bladeMaterials.c_str( ), bladeMaterials.Length( ) );
		if ( success ) {
			owned.Append( materialPath );
		}
	}
	idStr definition =
		"model saber_hilt_model\n{\nmesh models/jk2/saber_hilt.md5mesh\n}\n"
		"entityDef saber_view_style\n{\n\"viewoffset\" \"0 0 0\"\n}\n"
		"entityDef weapon_saber\n{\n\"weaponclass\" \"jkxWeaponSaber\"\n"
		"\"model_view\" \"saber_hilt_model\"\n\"model_world\" \"saber_hilt_model\"\n"
		"\"def_viewStyle\" \"saber_view_style\"\n\"def_viewStyle1\" \"saber_view_style\"\n"
		"\"ammoRequired\" \"0\"\n\"clipSize\" \"0\"\n\"zoomFov\" \"-1\"\n"
		"\"saber_native_presentation\" \"1\"\n"
		"\"saber_player_attack\" \"BOTH_A1_T__B_\"\n\"saber_player_directional\" \"1\"\n\"saber_player_styles\" \"1\"\n"
		"\"def_damage\" \"damage_saber_1\"\n"
		"\"snd_swing\" \"saber_swing\"\n\"snd_block\" \"saber_block\"\n"
		"\"snd_on\" \"saber_on\"\n\"snd_off\" \"saber_off\"\n\"snd_hum\" \"saber_hum\"\n"
		"\"inv_name\" \"#str_981127\"\n";
	definition += va( "\"joint_attach\" \"%s\"\n", handJoint.c_str( ) );
	AppendJK2SaberTag( definition, "saber_hand", handJoint, hand );
	AppendJK2SaberTag( definition, "saber_flash", flashJoint, flash );
	definition += "}\nentityDef player_kyle_saber\n{\n\"inherit\" \"player_kyle\"\n"
				  "\"model\" \"kyle_saber_style_model\"\n\"def_weapon2\" \"weapon_saber\"\n}\n";
	if ( success && PublishGeneratedFile( output, definition.c_str( ), definition.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported retail hilt and production JK2 player saber declaration\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: player saber export failed; incomplete owned outputs removed" );
}

static void ExportJK2SaberStyles( const char *base ) {
	const idStr descriptor = "def/saber_styles.def";
	if ( fileSystem->ReadFile( "def/saber_directions.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-saber-directions before the medium and strong saber clips" );
		return;
	}
	if ( fileSystem->ReadFile( descriptor, NULL ) >= 0 || fileSystem->ReadFile( descriptor + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: saber stance bundle already exists" );
		return;
	}
	const char *const clips[]  = { "BOTH_A2_BL_TR", "BOTH_A2_BR_TL", "BOTH_A2_TL_BR", "BOTH_A2_TR_BL", "BOTH_A2_T__B_",
								   "BOTH_A2__L__R", "BOTH_A2__R__L", "BOTH_A3_BL_TR", "BOTH_A3_BR_TL", "BOTH_A3_TL_BR",
								   "BOTH_A3_TR_BL", "BOTH_A3_T__B_", "BOTH_A3__L__R", "BOTH_A3__R__L" };
	const char *const mesh	   = "models/players/kyle/model.glm";
	const char *const skeleton = "models/players/_humanoid/_humanoid.gla";
	idStr			  definition = "model kyle_saber_style_model\n{\ninherit kyle_saber_directional_model\n";
	idList<idStr>	  owned;
	bool			  success = true;
	for ( const char *clip : clips ) {
		idStr stem = idStr( "saber_" ) + clip;
		stem.ToLower( );
		const int before = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, stem, NULL, clip, NULL, 0.0f, false, &owned );
		if ( owned.Num( ) != before + 1 ) {
			success = false;
			break;
		}
		definition += va( "anim %s models/jk2/%s.md5anim\n", clip, stem.c_str( ) );
	}
	definition += "}\n"
				  "entityDef damage_saber_1\n{\n"
				  "\"damage\" \"40\"\n\"noArmor\" \"1\"\n\"push\" \"0\"\n\"noDifficultyScale\" \"1\"\n}\n"
				  "entityDef damage_saber_2\n{\n\"inherit\" \"damage_saber_1\"\n\"damage\" \"60\"\n}\n"
				  "entityDef damage_saber_3\n{\n\"inherit\" \"damage_saber_1\"\n\"damage\" \"100\"\n}\n";
	if ( success && PublishGeneratedFile( descriptor, definition.c_str( ), definition.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported fourteen authored JK2 medium and strong directional saber clips\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: saber stance export failed; incomplete owned outputs removed" );
}

static void ExportJK2KylePresentation( const char *base ) {
	const char *const output	 = "def/kyle_presentation.def";
	const char *const mesh		 = "models/players/kyle/model.glm";
	const char *const skeleton	 = "models/players/_humanoid/_humanoid.gla";
	const char *const nativeMesh = "models/jk2/cinematic2_kyle.md5mesh";
	const char *const walk		 = "models/jk2/cinematic2_kyle_both_walk1.md5anim";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 ||
		 fileSystem->ReadFile( idStr( output ) + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: Kyle presentation output already exists" );
		return;
	}
	if ( fileSystem->ReadFile( nativeMesh, NULL ) <= 0 || fileSystem->ReadFile( walk, NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-cinematic2-actors before jk2-kyle-presentation" );
		return;
	}
	if ( fileSystem->ReadFile( "sound/footsteps.sndshd", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-npc-footsteps before jk2-kyle-presentation" );
		return;
	}
	const char *const stepClips[]	= { "BOTH_WALK1", "BOTH_RUN1", "BOTH_RUN2", "BOTH_WALKBACK1", "BOTH_RUNBACK1" };
	const int		  stepClipCount = sizeof( stepClips ) / sizeof( stepClips[ 0 ] );
	idList<int>		  stepFrames[ stepClipCount ];
	if ( !ReadJK2FootstepFrames( base, "kyle", "boot", stepClips, stepClipCount, stepFrames ) ) {
		return;
	}
	skeletalAttachment_t hand = { "*r_hand", idStr( ), vec3_origin, ang_zero };
	ExportSkeletal( base, mesh, skeleton, NULL, NULL, NULL, NULL, 0.0f, false, NULL, &hand );
	if ( hand.joint.Icmp( "rhang_tag_bone" ) != 0 ) {
		common->Warning( "jkxQ3Convert: Kyle's retail right-hand weapon tag is missing" );
		return;
	}
	const char *const clips[]	 = { "BOTH_STAND1",
									 "BOTH_RUN1",
									 "BOTH_RUN2",
									 "BOTH_WALKBACK1",
									 "BOTH_RUNBACK1",
									 "BOTH_STRAFE_LEFT1",
									 "BOTH_STRAFE_RIGHT1",
									 "BOTH_RUNSTRAFE_LEFT1",
									 "BOTH_RUNSTRAFE_RIGHT1",
									 "BOTH_CROUCH1IDLE",
									 "BOTH_CROUCH1WALK",
									 "BOTH_CROUCH1WALKBACK",
									 "BOTH_INAIR1",
									 "BOTH_INAIRBACK1",
									 "TORSO_WEAPONREADY2",
									 "TORSO_WEAPONREADY3",
									 "BOTH_ATTACK2",
									 "BOTH_ATTACK3",
									 "BOTH_DEATH1",
									 "BOTH_GUNSIT1",
									 "BOTH_BUTTON_HOLD",
									 "BOTH_BUTTON_RELEASE",
									 "TORSO_WEAPONIDLE2",
									 "TORSO_WEAPONIDLE3",
									 "BOTH_ATTACK4",
									 "TORSO_WEAPONREADY4",
									 "BOTH_THERMAL_READY",
									 "BOTH_THERMAL_THROW",
									 "TORSO_WEAPONREADY10",
									 "BOTH_STAND2",
									 "BOTH_SABERFAST_STANCE",
									 "BOTH_SABERSLOW_STANCE",
									 "BOTH_JUMP1",
									 "BOTH_JUMPBACK1",
									 "BOTH_JUMPLEFT1",
									 "BOTH_JUMPRIGHT1",
									 "BOTH_INAIRLEFT1",
									 "BOTH_INAIRRIGHT1",
									 "BOTH_LAND1",
									 "BOTH_LANDBACK1",
									 "BOTH_LANDLEFT1",
									 "BOTH_LANDRIGHT1",
									 "BOTH_ROLL_F",
									 "BOTH_ROLL_B",
									 "BOTH_ROLL_L",
									 "BOTH_ROLL_R" };
	idStr definition = va( "model kyle_gameplay_model\n{\nmesh %s\n"
						   "channel torso ( *lower_lumbar *Motion )\nchannel legs ( *origin -*lower_lumbar -*Motion )\n"
						   "anim idle models/jk2/kyle_both_stand1.md5anim\n",
						   nativeMesh );
	AppendJK2FootstepAnimation( definition, stepClips[ 0 ], walk, stepFrames[ 0 ] );
	idList<idStr> owned;
	bool		  success = true;
	for ( const char *clip : clips ) {
		idStr stem = idStr( "kyle_" ) + clip;
		stem.ToLower( );
		const int previous = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, stem, NULL, clip, NULL, 0.0f, false, &owned );
		if ( owned.Num( ) == previous ) {
			success = false;
			break;
		}
		const idStr path	 = "models/jk2/" + stem + ".md5anim";
		int			stepClip = 1;
		while ( stepClip < stepClipCount && idStr::Cmp( clip, stepClips[ stepClip ] ) != 0 ) {
			++stepClip;
		}
		if ( stepClip < stepClipCount ) {
			AppendJK2FootstepAnimation( definition, clip, path, stepFrames[ stepClip ] );
		} else {
			definition += va( "anim %s %s\n", clip, path.c_str( ) );
		}
	}
	char handBinding[ 512 ];
	idStr::snPrintf( handBinding, sizeof( handBinding ),
					 "}\nentityDef kyle_presentation\n{\n\"model\" \"kyle_gameplay_model\"\n"
					 "\"weapon_joint\" \"%s\"\n\"weapon_offset\" \"%.9g %.9g %.9g\"\n"
					 "\"weapon_angles\" \"%.9g %.9g %.9g\"\n}\n",
					 hand.joint.c_str( ), double( hand.offset.x ), double( hand.offset.y ), double( hand.offset.z ),
					 double( hand.angles.pitch ), double( hand.angles.yaw ), double( hand.angles.roll ) );
	definition += handBinding;
	definition +=
		"entityDef player_kyle\n{\n\"inherit_presentation\" \"kyle_presentation\"\n"
		"\"inherit\" \"player_bryar_e11\"\n\"player_body\" \"1\"\n\"snd_footstep\" \"footstep_boot\"\n"
		"\"def_head\" \"\"\n\"override_head\" \"\"\n\"skin\" \"\"\n\"spawn_skin\" \"\"\n"
		"\"ragdoll\" \"\"\n\"ik_numLegs\" \"0\"\n\"offsetModel\" \"0 0 24\"\n"
		"\"joint_hips\" \"pelvis\"\n\"joint_chest\" \"thoracic\"\n\"joint_head\" \"cranium\"\n"
		"\"joint_chestOffset\" \"thoracic\"\n\"joint_look_neck\" \"cervical\"\n\"joint_look_head\" \"cranium\"\n"
		"\"joint_leftEye\" \"leye\"\n\"joint_rightEye\" \"reye\"\n\"sound_bone\" \"cranium\"\n}\n";
	if ( success && PublishGeneratedFile( output, definition.c_str( ), definition.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported Kyle gameplay animation channels and retail right-hand tag\n" );
		return;
	}
	for ( int index = 0; index < owned.Num( ); ++index ) {
		fileSystem->RemoveFileChecked( owned[ index ] );
	}
	common->Warning( "jkxQ3Convert: Kyle presentation export failed; incomplete owned outputs removed" );
}

static void ExportJK2PlayerE11( const char *base ) {
	static const char *const inputs[]  = { "sound/weapons/blaster/fire.mp3", "sound/weapons/blaster/alt_fire.mp3",
										   "sound/weapons/blaster/select.mp3", "sound/weapons/w_pkup.wav" };
	static const char *const outputs[] = { "sound/jk2/e11_player_fire.wav",	  "sound/jk2/e11_player_alt_fire.wav",
										   "sound/jk2/e11_player_select.wav", "sound/jk2/e11_player_pickup.wav",
										   "sound/e11_player.sndshd",		  "def/e11_player.def",
										   "models/jk2/e11_pickup.lwo" };
	if ( fileSystem->ReadFile( "def/e11_view.def", NULL ) <= 0 ||
		 fileSystem->ReadFile( "models/jk2/e11_world.md5mesh", NULL ) <= 0 ||
		 fileSystem->ReadFile( "def/e11_effects.def", NULL ) <= 0 ) {
		common->Warning(
			"jkxQ3Convert: export jk2-e11-view, jk2-e11-effects and jk2-shuttle-guards before jk2-player-e11" );
		return;
	}
	for ( const char *output : outputs ) {
		if ( fileSystem->ReadFile( output, NULL ) >= 0 ||
			 fileSystem->ReadFile( idStr( output ) + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: player E-11 asset already exists: %s", output );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets, bspSettings_t( ) ) ) {
		common->Warning( "jkxQ3Convert: cannot open retail E-11 sounds" );
		return;
	}
	uint64_t outputBudget = 1024u * 1024u;
	uint64_t workBudget	  = bspSettings_t( ).maximumReferences;
	int		 written	  = 0;
	for ( const char *input : inputs ) {
		assetReference_t reference;
		if ( !ResolveIcarusSound( assets, input, reference ) ||
			 !ExportResolvedSound( assets, reference, outputs[ written ], 256u * 1024u, &outputBudget, &workBudget ) ) {
			break;
		}
		++written;
	}
	static const char sound[] = "e11_player_fire\n{\nsound/jk2/e11_player_fire.wav\n}\n"
								"e11_player_alt_fire\n{\nsound/jk2/e11_player_alt_fire.wav\n}\n"
								"e11_player_select\n{\nsound/jk2/e11_player_select.wav\n}\n"
								"e11_player_pickup\n{\nsound/jk2/e11_player_pickup.wav\n}\n";
	static const char definition[] =
		"entityDef player_bryar_e11\n{\n\"inherit\" \"player_bryar\"\n"
		"\"def_weapon1\" \"weapon_e11\"\n}\n"
		"entityDef item_e11\n{\n\"weapon_physics\" \"1\"\n\"spawnclass\" \"idMoveableItem\"\n"
		"\"model\" \"models/jk2/e11_pickup.lwo\"\n"
		"\"inv_weapon\" \"weapon_e11\"\n\"inv_ammo_blaster\" \"15\"\n"
		"\"inv_name\" \"#str_107400\"\n\"snd_acquire\" \"e11_player_pickup\"\n"
		"\"triggerbounds\" \"32 32 24\"\n\"mins\" \"-7 -2 -4\"\n\"maxs\" \"16 3 8\"\n"
		"\"spin\" \"0\"\n\"respawn\" \"0\"\n\"no_respawn\" \"1\"\n}\n"
		"entityDef e11_view_style\n{\n\"viewoffset\" \"-1 0 1\"\n}\n"
		"entityDef weapon_e11\n{\n\"inherit\" \"weapon_blaster\"\n"
		"\"weaponclass\" \"jkxWeaponE11\"\n\"model_view\" \"e11_view_model\"\n"
		"\"model_world\" \"e11_world_model\"\n\"joint_attach\" \"PST_ATTACHER\"\n"
		"\"joint_view_barrel\" \"tag_flash\"\n\"joint_view_flash\" \"tag_flash\"\n"
		"\"def_viewStyle\" \"e11_view_style\"\n\"def_viewStyle1\" \"e11_view_style\"\n"
		"\"launchFromBarrel\" \"1\"\n\"flashViewOffset\" \"0 0 0\"\n\"flashColor\" \"0.75 0.1 0.1\"\n"
		"\"flashRadius\" \"75\"\n\"flashTime\" \"0.03\"\n"
		"\"zoomFov\" \"-1\"\n\"clipSize\" \"0\"\n\"ammoType\" \"ammo_blaster\"\n\"ammoRequired\" \"1\"\n"
		"\"fireRate\" \"0.35\"\n\"altFireRate\" \"0.15\"\n\"spread\" \"0.5\"\n\"altSpread\" \"1.5\"\n"
		"\"def_hitscan\" \"\"\n\"def_projectile\" \"e11_player_projectile\"\n"
		"\"def_altprojectile\" \"e11_player_projectile\"\n"
		"\"def_npcprojectile\" \"projectile_e11_guard\"\n\"def_npcaltprojectile\" \"projectile_e11_guard\"\n"
		"\"snd_fire\" \"e11_player_fire\"\n\"snd_alt_fire\" \"e11_player_alt_fire\"\n"
		"\"snd_raise\" \"e11_player_select\"\n"
		"\"fx_muzzleflash\" \"effects/jk2/e11_flash.fx\"\n"
		"\"fx_altmuzzleflash\" \"effects/jk2/e11_flash.fx\"\n"
		"\"fx_muzzleflash_world\" \"\"\n\"fx_altmuzzleflash_world\" \"\"\n}\n"
		"entityDef e11_player_projectile\n{\n\"corpse_impacts\" \"1\"\n\"inherit\" "
		"\"e11_bolt_projectile\"\n"
		"\"def_damage\" \"damage_e11_player\"\n\"def_splash_damage\" \"\"\n"
		"\"velocity\" \"2300 0 0\"\n\"fuse\" \"10\"\n\"snd_fly\" \"\"\n}\n"
		"entityDef damage_e11_player\n{\n\"impact_push\" \"300\"\n\"inherit\" \"damage_blaster\"\n"
		"\"damage\" \"20\"\n\"scaleEntityDamage\" \"1\"\n}\n";
	if ( written == 4 && PublishGeneratedFile( outputs[ written ], sound, sizeof( sound ) - 1 ) ) {
		++written;
	}
	if ( written == 5 && PublishGeneratedFile( outputs[ written ], definition, sizeof( definition ) - 1 ) ) {
		++written;
		ExportSkeletal( base, "models/weapons2/blaster_r/blaster_w.glm", "*default", "e11_pickup", NULL, NULL, "-",
						0.0f, false, NULL, NULL, NULL, NULL, 1, true );
	}
	if ( written == 6 && fileSystem->ReadFile( outputs[ written ], NULL ) > 0 ) {
		common->Printf( "jkxQ3Convert: exported native player E-11 definition and four retail cues\n" );
		return;
	}
	while ( written > 0 ) {
		--written;
		if ( !fileSystem->RemoveFileChecked( outputs[ written ] ) ) {
			common->Warning( "jkxQ3Convert: cannot remove failed E-11 player output '%s'", outputs[ written ] );
		}
	}
	common->Warning( "jkxQ3Convert: player E-11 export failed" );
}

static void ExportJK2PlayerBaton( const char *base ) {
	static const char *const cues[]	   = { "fire", "hit" };
	static const char *const sources[] = { "sound/weapons/baton/fire.mp3", "sound/weapons/baton/flesh_impact.wav" };
	const char				*definitionPath = "def/player_baton.def";
	const char				*soundPath		= "sound/player_baton.sndshd";
	const char				*weapon			= "models/weapons2/stun_baton/baton_w.glm";
	if ( fileSystem->ReadFile( definitionPath, NULL ) >= 0 || fileSystem->ReadFile( soundPath, NULL ) >= 0 ||
		 fileSystem->ReadFile( "models/jk2/baton_world.md5mesh", NULL ) >= 0 ||
		 fileSystem->ReadFile( "models/jk2/baton_pickup.lwo", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: player baton bundle already exists" );
		return;
	}
	idList<idStr> owned;
	bool		  success = ExportJK2TaggedWeaponView( base, JK2_VIEW_BATON, &owned );
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, weapon, "*default", "baton_world", NULL, NULL, "-", 0.0f, false, &owned );
		success = owned.Num( ) > before;
	}
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, weapon, "*default", "baton_pickup", NULL, NULL, "-", 0.0f, false, &owned, NULL, NULL,
						NULL, 1, true );
		success = owned.Num( ) > before;
	}
	assetSet_t assets;
	success = success && OpenSources( base, assets );
	idStr	 sounds;
	uint64_t outputBudget = 1024u * 1024u;
	uint64_t workBudget	  = bspSettings_t( ).maximumReferences;
	for ( int i = 0; success && i < 2; ++i ) {
		const idStr		 cue	= idStr( "baton_" ) + cues[ i ];
		const idStr		 output = "sound/jk2/" + cue + ".wav";
		assetReference_t reference;
		success = fileSystem->ReadFile( output, NULL ) < 0 && ResolveIcarusSound( assets, sources[ i ], reference ) &&
				  ExportResolvedSound( assets, reference, output, 256u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			owned.Append( output );
			sounds += va( "%s\n{\n%s\n}\n", cue.c_str( ), output.c_str( ) );
		}
	}
	if ( success ) {
		success = PublishGeneratedFile( soundPath, sounds.c_str( ), sounds.Length( ) );
		if ( success ) {
			owned.Append( soundPath );
		}
	}
	const char definition[] =
		"model baton_world_model\n{\nmesh models/jk2/baton_world.md5mesh\n}\n"
		"entityDef baton_view_style\n{\n\"viewoffset\" \"0 0 0\"\n}\n"
		"entityDef weapon_baton\n{\n\"inherit\" \"weapon_blaster\"\n\"weaponclass\" \"jkxWeaponBaton\"\n"
		"\"model_view\" \"baton_view_model\"\n\"model_world\" \"baton_world_model\"\n"
		"\"joint_attach\" \"PST_ATTACHER\"\n\"def_viewStyle\" \"baton_view_style\"\n"
		"\"def_viewStyle1\" \"baton_view_style\"\n\"clipSize\" \"0\"\n\"ammoType\" \"\"\n"
		"\"ammoRequired\" \"0\"\n\"zoomFov\" \"-1\"\n\"fireRate\" \"0.4\"\n\"altFireRate\" \"0.4\"\n"
		"\"def_projectile\" \"\"\n\"def_altprojectile\" \"\"\n\"def_hitscan\" \"\"\n"
		"\"snd_fire\" \"baton_fire\"\n\"snd_hit\" \"baton_hit\"\n}\n"
		"entityDef damage_baton\n{\n\"damage\" \"20\"\n\"noDifficultyScale\" \"1\"\n"
		"\"noDynamicProtection\" \"1\"\n}\n"
		"entityDef item_baton\n{\n\"spawnclass\" \"idItem\"\n"
		"\"model\" \"models/jk2/baton_pickup.lwo\"\n\"inv_weapon\" \"weapon_baton\"\n"
		"\"inv_name\" \"#str_981117\"\n\"mins\" \"-8 -8 0\"\n\"maxs\" \"8 8 12\"\n"
		"\"spin\" \"0\"\n\"no_respawn\" \"1\"\n}\n"
		"entityDef player_kyle_baton\n{\n\"inherit\" \"player_kyle\"\n"
		"\"def_weapon12\" \"weapon_baton\"\n}\n";
	if ( success && PublishGeneratedFile( definitionPath, definition, sizeof( definition ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported optional JK2 player stun baton bundle\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: player stun baton export failed" );
}

static void ExportJK2PlayerBowcaster( const char *base ) {
	if ( fileSystem->ReadFile( "def/player_thermal.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-player-thermal before the Bowcaster bundle" );
		return;
	}
	const idStr definitionPath = "def/player_bowcaster.def";
	const idStr soundPath	   = "sound/player_bowcaster.sndshd";
	const idStr materialPath   = "materials/jk2/bowcaster.mtr";
	const idStr effectPath	   = "effects/jk2/bowcaster_impact.fx";
	const idStr worldPath	   = "models/jk2/bowcaster_world.md5mesh";
	const idStr outputs[]	   = { definitionPath,
								   soundPath,
								   materialPath,
								   effectPath,
								   worldPath,
								   "textures/jk2/bowcaster_line.jpg",
								   "textures/jk2/bowcaster_flare.jpg",
								   "textures/jk2/bowcaster_icon.tga" };
	for ( const idStr &path : outputs ) {
		if ( fileSystem->ReadFile( path, NULL ) >= 0 || fileSystem->ReadFile( path + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: player Bowcaster bundle already exists: %s", path.c_str( ) );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	bool		  success = ExportJK2TaggedWeaponView( base, JK2_VIEW_BOWCASTER, &owned );
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, "models/weapons2/bowcaster/bowcaster_w.glm", "*default", "bowcaster_world", NULL, NULL,
						"-", 0.0f, false, &owned );
		success = owned.Num( ) > before;
	}
	const char *const imageSources[] = { "gfx/effects/sabers/green_line.jpg", "gfx/effects/whiteflare.jpg",
										 "gfx/hud/w_icon_bowcaster.tga" };
	const char *const imageOutputs[] = { "textures/jk2/bowcaster_line.jpg", "textures/jk2/bowcaster_flare.jpg",
										 "textures/jk2/bowcaster_icon.tga" };
	for ( int i = 0; success && i < 3; ++i ) {
		assetReference_t	  source;
		idList<unsigned char> bytes;
		success = assets.Find( imageSources[ i ], source ) && assets.Read( source, bytes, 512u * 1024u ) &&
				  PublishGeneratedFile( imageOutputs[ i ], bytes.Ptr( ), bytes.Num( ) );
		if ( success ) {
			owned.Append( imageOutputs[ i ] );
		}
	}
	const char *const cueNames[]   = { "fire", "alt_fire", "charge", "ricochet", "hit_wall", "select" };
	const char *const cueSources[] = { "fire.mp3",	   "alt_fire.mp3", "altcharge.mp3",
									   "bc_ricco.mp3", "hit_wall.mp3", "select.mp3" };
	idStr			  sounds;
	uint64_t		  outputBudget = 4u * 1024u * 1024u;
	uint64_t		  workBudget   = bspSettings_t( ).maximumReferences;
	for ( int i = 0; success && i < 6; ++i ) {
		assetReference_t source;
		const idStr		 retail = idStr( "sound/weapons/bowcaster/" ) + cueSources[ i ];
		const idStr		 sample = va( "sound/jk2/bowcaster_%s.wav", cueNames[ i ] );
		success = ResolveIcarusSound( assets, retail.c_str( ), source ) &&
				  ExportResolvedSound( assets, source, sample, 512u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			owned.Append( sample );
			sounds += va( "bowcaster_%s\n{\n%s\n}\n", cueNames[ i ], sample.c_str( ) );
		}
	}
	const char		  materials[] = "jkx/bowcaster/line\n"
									"{\n"
									"translucent\n"
									"noShadows\n"
									"twoSided\n"
									"{\n"
									"blend add\n"
									"map textures/jk2/bowcaster_line.jpg\n"
									"colored\n"
									"}\n"
									"}\n"
									"jkx/bowcaster/flare\n"
									"{\n"
									"translucent\n"
									"noShadows\n"
									"twoSided\n"
									"{\n"
									"blend add\n"
									"map textures/jk2/bowcaster_flare.jpg\n"
									"clamp\n"
									"colored\n"
									"}\n"
									"}\n"
									"";
	const char		  effect[]	  = "effect effects/jk2/bowcaster_impact\n"
									"{\n"
									"size 64\n"
									"spawner \"impact\"\n"
									"{\n"
									"count 1,1\n"
									"sprite\n"
									"{\n"
									"duration 0.2,0.2\n"
									"blend add\n"
									"material \"jkx/bowcaster/flare\"\n"
									"start { size { point 14,14 } fade { point 1 } tint { point 0.2,0.8,0.1 } }\n"
									"end { size { point 28,28 } fade { point 0 } }\n"
									"}\n"
									"}\n"
									"}\n"
									"";
	const idStr		  textPaths[] = { soundPath, materialPath, effectPath };
	const char *const texts[]	  = { sounds.c_str( ), materials, effect };
	for ( int i = 0; success && i < 3; ++i ) {
		success = PublishGeneratedFile( textPaths[ i ], texts[ i ], strlen( texts[ i ] ) );
		if ( success ) {
			owned.Append( textPaths[ i ] );
		}
	}
	// Reproduce the historical feature/jkx native green axial bolt profile.
	// Charge/cost/spread and the five 0.65-damped ricochets match 1b7f5a605.
	const char definitions[] = "model bowcaster_world_model\n"
							   "{\n"
							   "mesh models/jk2/bowcaster_world.md5mesh\n"
							   "}\n"
							   "entityDef bowcaster_view_style\n"
							   "{\n"
							   "\"viewoffset\" \"0 0 0\"\n"
							   "}\n"
							   "entityDef player_kyle_bowcaster\n"
							   "{\n"
							   "\"inherit\" \"player_kyle_thermal\"\n"
							   "\"def_weapon4\" \"weapon_bowcaster\"\n"
							   "}\n"
							   "entityDef weapon_bowcaster\n"
							   "{\n"
							   "\"inherit\" \"weapon_blaster\"\n"
							   "\"weaponclass\" \"jkxWeaponBowcaster\"\n"
							   "\"model_view\" \"bowcaster_view_model\"\n"
							   "\"model_view_strogg\" \"bowcaster_view_model\"\n"
							   "\"model_world\" \"bowcaster_world_model\"\n"
							   "\"joint_attach\" \"PST_ATTACHER\"\n"
							   "\"joint_view_barrel\" \"tag_flash\"\n"
							   "\"joint_view_flash\" \"tag_flash\"\n"
							   "\"launchFromBarrel\" \"1\"\n"
							   "\"def_viewStyle\" \"bowcaster_view_style\"\n"
							   "\"def_viewStyle1\" \"bowcaster_view_style\"\n"
							   "\"clipSize\" \"0\"\n"
							   "\"ammoType\" \"\"\n"
							   "\"ammoRequired\" \"0\"\n"
							   "\"power_cell_ammo\" \"1\"\n"
							   "\"zoomFov\" \"-1\"\n"
							   "\"fireRate\" \"0.75\"\n"
							   "\"altFireRate\" \"0.4\"\n"
							   "\"def_projectile\" \"bowcaster_projectile\"\n"
							   "\"def_altprojectile\" \"bowcaster_alt_projectile\"\n"
							   "\"def_hitscan\" \"\"\n"
							   "\"def_althitscan\" \"\"\n"
							   "\"snd_fire\" \"bowcaster_fire\"\n"
							   "\"snd_alt_fire\" \"bowcaster_alt_fire\"\n"
							   "\"snd_charge\" \"bowcaster_charge\"\n"
							   "\"snd_raise\" \"bowcaster_select\"\n"
							   "\"inv_icon\" \"textures/jk2/bowcaster_icon\"\n"
							   "\"inv_name\" \"#str_981123\"\n"
							   "\"flashColor\" \"0.1 0.8 0.1 1\"\n"
							   "\"flashRadius\" \"100\"\n"
							   "\"flashTime\" \"0.035\"\n"
							   "\"primary_flash_color\" \"0.1 0.8 0.1\"\n"
							   "\"alt_flash_color\" \"0.1 0.8 0.1\"\n"
							   "\"fx_muzzleflash\" \"\"\n"
							   "\"fx_altmuzzleflash\" \"\"\n"
							   "\"fx_muzzleflash_world\" \"\"\n"
							   "\"fx_altmuzzleflash_world\" \"\"\n"
							   "}\n"
							   "entityDef bowcaster_damage\n"
							   "{\n\"impact_push\" \"300\"\n\"blast_push\" \"1800\"\n"
							   "\"damage\" \"45\"\n"
							   "\"noDifficultyScale\" \"1\"\n"
							   "}\n"
							   "entityDef bowcaster_projectile\n"
							   "{\n\"corpse_impacts\" \"1\"\n"
							   "\"inherit\" \"projectile_blaster\"\n"
							   "\"spawnclass\" \"jkxBoltProjectile\"\n"
							   "\"def_bolt\" \"bowcaster_bolt\"\n"
							   "\"def_damage\" \"bowcaster_damage\"\n"
							   "\"def_splash_damage\" \"\"\n"
							   "\"velocity\" \"1300 0 0\"\n"
							   "\"gravity\" \"0\"\n"
							   "\"fuse\" \"10\"\n"
							   "\"detonate_on_fuse\" \"1\"\n"
							   "\"detonate_on_world\" \"1\"\n"
							   "\"detonate_on_actor\" \"1\"\n"
							   "\"bounce\" \"0\"\n"
							   "\"bounce_count\" \"0\"\n"
							   "\"model\" \"\"\n"
							   "\"model_tracer\" \"\"\n"
							   "\"fx_fly\" \"\"\n"
							   "\"snd_fly\" \"\"\n"
							   "\"snd_tracer\" \"\"\n"
							   "\"fx_impact\" \"effects/jk2/bowcaster_impact.fx\"\n"
							   "\"snd_explode\" \"bowcaster_hit_wall\"\n"
							   "\"mins\" \"-2 -2 -2\"\n"
							   "\"maxs\" \"2 2 2\"\n"
							   "\"mtr_light_shader\" \"lights/defaultPointLight\"\n"
							   "\"light_radius\" \"48\"\n"
							   "\"light_color\" \"0.1 0.8 0.1\"\n"
							   "}\n"
							   "entityDef bowcaster_alt_projectile\n"
							   "{\n"
							   "\"inherit\" \"bowcaster_projectile\"\n"
							   "\"bowcaster_alt\" \"1\"\n"
							   "\"bounce\" \"0.65\"\n"
							   "\"bounce_count\" \"5\"\n"
							   "\"detonate_on_world\" \"0\"\n"
							   "\"detonate_on_fuse\" \"0\"\n"
							   "\"snd_ricochet\" \"bowcaster_ricochet\"\n"
							   "}\n"
							   "entityDef bowcaster_bolt\n"
							   "{\n"
							   "\"layers\" \"1\"\n"
							   "\"layer0_extent\" \"8 -24 3\"\n"
							   "\"layer0_color\" \"1 1 1 1\"\n"
							   "\"layer0_material\" \"jkx/bowcaster/line\"\n"
							   "}\n"
							   "";
	if ( success && PublishGeneratedFile( definitionPath, definitions, sizeof( definitions ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported optional JK2 player Bowcaster bundle\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: player Bowcaster export failed; incomplete owned outputs removed" );
}

static void ExportJK2PlayerRepeater( const char *base ) {
	const idStr defPath		  = "def/player_repeater.def";
	const idStr soundPath	  = "sound/player_repeater.sndshd";
	const idStr materialPath  = "materials/jk2/repeater.mtr";
	const idStr worldPath	  = "models/jk2/repeater_world.md5mesh";
	const idStr outputPaths[] = { defPath, soundPath, materialPath, worldPath };
	for ( const idStr &path : outputPaths ) {
		if ( fileSystem->ReadFile( path, NULL ) >= 0 || fileSystem->ReadFile( path + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: player repeater bundle already exists: %s", path.c_str( ) );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	bool		  success = ExportJK2TaggedWeaponView( base, JK2_VIEW_REPEATER, &owned );
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, "models/weapons2/heavy_repeater/heavy_repeater_w.glm", "*default", "repeater_world", NULL,
						NULL, "-", 0.0f, false, &owned );
		success = owned.Num( ) > before;
	}

	const char *const imageSources[] = { "gfx/misc/spark.jpg", "gfx/effects/flare1.jpg", "gfx/effects/whiteflare.jpg",
										 "gfx/effects/shock_ball.jpg", "gfx/hud/w_icon_repeater.tga" };
	const char *const imageOutputs[] = { "textures/jk2/repeater_spark.jpg", "textures/jk2/repeater_flare.jpg",
										 "textures/jk2/repeater_whiteflare.jpg", "textures/jk2/repeater_shock.jpg",
										 "textures/jk2/repeater_icon.tga" };
	for ( int i = 0; success && i < 5; ++i ) {
		assetReference_t	  source;
		idList<unsigned char> bytes;
		success = assets.Find( imageSources[ i ], source ) && assets.Read( source, bytes, 512u * 1024u ) &&
				  PublishGeneratedFile( imageOutputs[ i ], bytes.Ptr( ), bytes.Num( ) );
		if ( success ) {
			owned.Append( imageOutputs[ i ] );
		}
	}
	const char *const cueNames[]   = { "fire", "alt_fire", "hit_wall", "alt_explode", "select" };
	const char *const cueSources[] = { "fire.wav", "alt_fire.mp3", "hit_wall.mp3", "alt_explode.mp3", "select.mp3" };
	idStr			  sounds;
	uint64_t		  outputBudget = 4u * 1024u * 1024u;
	uint64_t		  workBudget   = bspSettings_t( ).maximumReferences;
	for ( int i = 0; success && i < 5; ++i ) {
		const idStr		 sourceName = "sound/weapons/repeater/" + idStr( cueSources[ i ] );
		const idStr		 sample		= va( "sound/jk2/repeater_%s.wav", cueNames[ i ] );
		assetReference_t source;
		success = ResolveIcarusSound( assets, sourceName, source ) &&
				  ExportResolvedSound( assets, source, sample, 512u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			owned.Append( sample );
			sounds += va( "repeater_%s\n{\n%s\n}\n", cueNames[ i ], sample.c_str( ) );
		}
	}
	if ( success ) {
		success = PublishGeneratedFile( soundPath, sounds.c_str( ), sounds.Length( ) );
		if ( success ) {
			owned.Append( soundPath );
		}
	}

	const char *const layerNames[] = { "spark", "flare", "whiteflare", "shock" };
	idStr			  materials;
	for ( const char *layer : layerNames ) {
		materials += va( "jkx/repeater/%s\n{\ntranslucent\nnoShadows\ntwoSided\n"
						 "{\nblend add\nmap textures/jk2/repeater_%s.jpg\nclamp\ncolored\n}\n}\n",
						 layer, layer );
	}
	if ( success ) {
		success = PublishGeneratedFile( materialPath, materials.c_str( ), materials.Length( ) );
		if ( success ) {
			owned.Append( materialPath );
		}
	}

	// Retail weapons.dat specifies the two costs and fire periods. Native
	// bounds/colors below use the authored repeater EFX and g_weapon.cpp.
	const char definition[] =
		"model repeater_world_model\n{\nmesh models/jk2/repeater_world.md5mesh\n}\n"
		"entityDef repeater_view_style\n{\n\"viewoffset\" \"0 0 0\"\n}\n"
		"entityDef player_kyle_repeater\n{\n\"inherit\" \"player_kyle\"\n"
		"\"def_weapon5\" \"weapon_repeater\"\n}\n"
		"entityDef weapon_repeater\n{\n\"inherit\" \"weapon_blaster\"\n\"weaponclass\" \"jkxWeaponRepeater\"\n"
		"\"model_view\" \"repeater_view_model\"\n\"model_view_strogg\" \"repeater_view_model\"\n"
		"\"model_world\" \"repeater_world_model\"\n\"joint_attach\" \"PST_ATTACHER\"\n"
		"\"joint_view_barrel\" \"tag_flash\"\n\"joint_view_flash\" \"tag_flash\"\n\"launchFromBarrel\" \"1\"\n"
		"\"def_viewStyle\" \"repeater_view_style\"\n\"def_viewStyle1\" \"repeater_view_style\"\n"
		"\"clipSize\" \"0\"\n\"ammoType\" \"\"\n\"ammoRequired\" \"0\"\n\"metal_bolt_ammo\" \"1\"\n"
		"\"zoomFov\" \"-1\"\n\"fireRate\" \"0.05\"\n\"altFireRate\" \"0.8\"\n"
		"\"def_projectile\" \"repeater_primary_projectile\"\n\"def_altprojectile\" "
		"\"repeater_alt_projectile\"\n"
		"\"def_hitscan\" \"\"\n\"def_althitscan\" \"\"\n"
		"\"snd_fire\" \"repeater_fire\"\n\"snd_alt_fire\" \"repeater_alt_fire\"\n"
		"\"snd_raise\" \"repeater_select\"\n\"inv_icon\" \"textures/jk2/repeater_icon\"\n"
		"\"inv_name\" \"#str_981118\"\n"
		"\"flashColor\" \"1 0.7 0.2 1\"\n\"flashRadius\" \"125\"\n\"flashTime\" \"0.035\"\n"
		"\"primary_flash_color\" \"1 0.7 0.2\"\n\"alt_flash_color\" \"0.3 0.3 1\"\n"
		"\"fx_muzzleflash\" \"\"\n\"fx_altmuzzleflash\" \"\"\n"
		"\"fx_muzzleflash_world\" \"\"\n\"fx_altmuzzleflash_world\" \"\"\n}\n"
		"entityDef repeater_primary_projectile\n{\n\"corpse_impacts\" \"1\"\n\"inherit\" "
		"\"projectile_blaster\"\n"
		"\"spawnclass\" \"jkxBoltProjectile\"\n\"def_bolt\" \"repeater_primary_bolt\"\n"
		"\"def_damage\" \"repeater_primary_damage\"\n\"def_splash_damage\" \"\"\n"
		"\"velocity\" \"1600 0 0\"\n\"gravity\" \"0\"\n\"fuse\" \"10\"\n\"detonate_on_fuse\" \"0\"\n"
		"\"detonate_on_world\" \"1\"\n\"detonate_on_actor\" \"1\"\n\"shield_reflectable\" \"1\"\n"
		"\"model\" \"\"\n\"model_tracer\" \"\"\n\"fx_fly\" \"\"\n\"snd_fly\" \"\"\n\"snd_tracer\" \"\"\n"
		"\"fx_impact\" \"\"\n\"snd_explode\" \"repeater_hit_wall\"\n"
		"\"mtr_light_shader\" \"lights/defaultPointLight\"\n\"light_radius\" \"48\"\n\"light_color\" \"1 0.7 0.2\"\n"
		"\"mins\" \"-1 -1 -1\"\n\"maxs\" \"1 1 1\"\n}\n"
		"entityDef repeater_alt_projectile\n{\n\"inherit\" \"repeater_primary_projectile\"\n"
		"\"def_bolt\" \"repeater_alt_bolt\"\n\"repeater_alt\" \"1\"\n\"shield_reflectable\" \"0\"\n"
		"\"def_damage\" \"repeater_alt_damage\"\n\"def_splash_damage\" \"repeater_alt_damage\"\n"
		"\"velocity\" \"1100 0 0\"\n\"gravity\" \"0.750469043\"\n"
		"\"mins\" \"-3 -3 -3\"\n\"maxs\" \"3 3 3\"\n"
		"\"light_radius\" \"96\"\n\"light_color\" \"0.3 0.3 1\"\n\"snd_explode\" \"repeater_alt_explode\"\n"
		"\"fx_impact\" \"effects/jk2/repeater_concussion.fx\"\n}\n"
		"entityDef repeater_primary_damage\n{\n\"impact_push\" \"300\"\n\"blast_push\" "
		"\"1800\"\n\"damage\" \"8\"\n\"noDifficultyScale\" \"1\"\n}\n"
		"entityDef repeater_alt_damage\n{\n\"impact_push\" \"300\"\n\"blast_push\" \"1800\"\n\"damage\" "
		"\"60\"\n\"radius\" \"128\"\n\"noDifficultyScale\" \"1\"\n}\n"
		"entityDef repeater_primary_bolt\n{\n\"layers\" \"3\"\n"
		"\"layer0_sprite\" \"1\"\n\"layer0_extent\" \"0 0 1.6\"\n\"layer0_color\" \"1 1 1 0.9\"\n"
		"\"layer0_material\" \"jkx/repeater/spark\"\n"
		"\"layer1_sprite\" \"1\"\n\"layer1_extent\" \"0 0 6\"\n\"layer1_color\" \"1 0.7 0.2 0.15\"\n"
		"\"layer1_material\" \"jkx/repeater/spark\"\n"
		"\"layer2_sprite\" \"1\"\n\"layer2_extent\" \"0 0 9.5\"\n\"layer2_color\" \"1 0.7 0.2 0.15\"\n"
		"\"layer2_material\" \"jkx/repeater/flare\"\n}\n"
		"entityDef repeater_alt_bolt\n{\n\"layers\" \"3\"\n"
		"\"layer0_sprite\" \"1\"\n\"layer0_extent\" \"0 0 28\"\n\"layer0_color\" \"0.3 0.3 1 1\"\n"
		"\"layer0_material\" \"jkx/repeater/whiteflare\"\n"
		"\"layer1_sprite\" \"1\"\n\"layer1_extent\" \"0 0 34\"\n\"layer1_color\" \"0.15 0.15 0.5 1\"\n"
		"\"layer1_material\" \"jkx/repeater/flare\"\n"
		"\"layer2_sprite\" \"1\"\n\"layer2_extent\" \"0 0 13\"\n\"layer2_color\" \"1 1 1 1\"\n"
		"\"layer2_material\" \"jkx/repeater/shock\"\n}\n";
	const idStr effectPath = "effects/jk2/repeater_concussion.fx";
	const char	effect[]   = "effect effects/jk2/repeater_concussion\n{\nsize 128\n"
							 "spawner \"blast\"\n{\ncount 1,1\nsprite\n{\nduration 0.35,0.35\nblend add\n"
							 "material \"jkx/repeater/shock\"\nstart { size { point 28,28 } fade { point 1 } }\n"
							 "end { size { point 84,84 } fade { point 0 } }\n}\n}\n}\n";
	if ( success ) {
		success = PublishGeneratedFile( effectPath, effect, sizeof( effect ) - 1 );
		if ( success ) {
			owned.Append( effectPath );
		}
	}
	if ( success && PublishGeneratedFile( defPath, definition, sizeof( definition ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported native JK2 player Heavy Repeater bundle\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: player Heavy Repeater export failed" );
}

static void ExportJK2PlayerRocket( const char *base ) {
	const idStr defPath		 = "def/player_rocket.def";
	const idStr soundPath	 = "sound/player_rocket.sndshd";
	const idStr materialPath = "materials/jk2/rocket.mtr";
	const idStr effectPath	 = "effects/jk2/rocket_explosion.fx";
	if ( fileSystem->ReadFile( "def/player_flechette.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-player-flechette before the rocket bundle" );
		return;
	}
	const idStr outputPaths[] = { defPath, soundPath, materialPath, effectPath };
	for ( const idStr &path : outputPaths ) {
		if ( fileSystem->ReadFile( path, NULL ) >= 0 || fileSystem->ReadFile( path + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: player rocket bundle already exists: %s", path.c_str( ) );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	bool		  success = ExportJK2TaggedWeaponView( base, JK2_VIEW_ROCKET, &owned );
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, "models/weapons2/merr_sonn/merr_sonn_w.glm", "*default", "rocket_world", NULL, NULL, "-",
						0.0f, false, &owned );
		success = owned.Num( ) > before &&
				  ExportStaticMd3( base, "models/weapons2/merr_sonn/projectile.md3", "rocket_projectile", &owned );
	}

	struct image_t {
		const char *source;
		const char *output;
	};

	const image_t images[] = { { "gfx/effects/whiteglow.jpg", "textures/jk2/rocket_glow.jpg" },
							   { "gfx/hud/w_icon_merrsonn.tga", "textures/jk2/rocket_icon.tga" } };
	for ( const image_t &image : images ) {
		if ( !success ) {
			break;
		}
		assetReference_t	  source;
		idList<unsigned char> bytes;
		success = assets.Find( image.source, source ) && assets.Read( source, bytes, 512u * 1024u ) &&
				  PublishGeneratedFile( image.output, bytes.Ptr( ), bytes.Num( ) );
		if ( success ) {
			owned.Append( image.output );
		}
	}

	struct cue_t {
		const char *source;
		const char *name;
		bool		loop;
	};

	const cue_t cues[] = { { "fire.mp3", "fire", false },		 { "alt_fire.mp3", "alt_fire", false },
						   { "hit_wall.mp3", "impact", false },	 { "lock.mp3", "lock", false },
						   { "missleloop.wav", "flight", true }, { "select.mp3", "select", false } };
	idStr		sounds;
	uint64_t	outputBudget = 4u * 1024u * 1024u;
	uint64_t	workBudget	 = bspSettings_t( ).maximumReferences;
	for ( const cue_t &cue : cues ) {
		if ( !success ) {
			break;
		}
		const idStr		 name	= "sound/weapons/rocket/" + idStr( cue.source );
		const idStr		 sample = va( "sound/jk2/rocket_%s.wav", cue.name );
		assetReference_t source;
		success = ResolveIcarusSound( assets, name, source ) &&
				  ExportResolvedSound( assets, source, sample, 512u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			owned.Append( sample );
			sounds += va( "rocket_%s\n{\n%s%s\n}\n", cue.name, cue.loop ? "looping\n" : "", sample.c_str( ) );
		}
	}
	const char		  materials[] = "jkx/rocket/glow\n{\ntranslucent\nnoShadows\ntwoSided\n"
									"{\nblend add\nmap textures/jk2/rocket_glow.jpg\nclamp\ncolored\n}\n}\n";
	const char		  effect[]	  = "effect effects/jk2/rocket_explosion\n{\nsize 160\n"
									"spawner \"blast\"\n{\ncount 1,1\nsprite\n{\nduration 0.4,0.4\nblend add\n"
									"material \"jkx/rocket/glow\"\nstart { size { point 36,36 } fade { point 1 } }\n"
									"end { size { point 96,96 } fade { point 0 } }\n}\n}\n}\n";
	const idStr		  textPaths[] = { soundPath, materialPath, effectPath };
	const char *const texts[]	  = { sounds.c_str( ), materials, effect };
	for ( int i = 0; success && i < 3; ++i ) {
		success = PublishGeneratedFile( textPaths[ i ], texts[ i ], strlen( texts[ i ] ) );
		if ( success ) {
			owned.Append( textPaths[ i ] );
		}
	}
	// Retail SP g_weapon.cpp specifies 100 direct and 100 splash damage
	// in a 160-unit radius, with alternate flight starting at half speed.
	const char definition[] =
		"model rocket_world_model\n{\nmesh models/jk2/rocket_world.md5mesh\n}\n"
		"entityDef rocket_view_style\n{\n\"viewoffset\" \"0 0 0\"\n}\n"
		"entityDef player_kyle_rocket\n{\n\"inherit\" \"player_kyle_flechette\"\n"
		"\"def_weapon8\" \"weapon_rocket\"\n\"ammo_rocketlauncher\" \"0\"\n"
		"\"max_ammo_rocketlauncher\" \"10\"\n}\n"
		"entityDef weapon_rocket\n{\n\"inherit\" \"weapon_blaster\"\n"
		"\"weaponclass\" \"jkxWeaponRocket\"\n"
		"\"model_view\" \"rocket_view_model\"\n\"model_view_strogg\" \"rocket_view_model\"\n"
		"\"model_world\" \"rocket_world_model\"\n\"joint_attach\" \"PST_ATTACHER\"\n"
		"\"joint_view_barrel\" \"tag_flash\"\n\"joint_view_flash\" \"tag_flash\"\n\"launchFromBarrel\" \"1\"\n"
		"\"def_viewStyle\" \"rocket_view_style\"\n\"def_viewStyle1\" \"rocket_view_style\"\n"
		"\"clipSize\" \"0\"\n\"ammoType\" \"ammo_rocketlauncher\"\n\"ammoRequired\" \"1\"\n"
		"\"zoomFov\" \"-1\"\n\"fireRate\" \"0.6\"\n\"altFireRate\" \"1\"\n"
		"\"def_projectile\" \"rocket_projectile\"\n\"def_altprojectile\" \"rocket_guided\"\n"
		"\"def_hitscan\" \"\"\n\"def_althitscan\" \"\"\n"
		"\"snd_fire\" \"rocket_fire\"\n\"snd_alt_fire\" \"rocket_alt_fire\"\n"
		"\"snd_lock\" \"rocket_lock\"\n\"snd_raise\" \"rocket_select\"\n"
		"\"inv_icon\" \"textures/jk2/rocket_icon\"\n\"inv_name\" \"#str_981120\"\n"
		"\"flashColor\" \"1 1 0.5 1\"\n\"flashRadius\" \"125\"\n\"flashTime\" \"0.045\"\n"
		"\"fx_muzzleflash\" \"\"\n\"fx_altmuzzleflash\" \"\"\n"
		"\"fx_muzzleflash_world\" \"\"\n\"fx_altmuzzleflash_world\" \"\"\n}\n"
		"entityDef rocket_projectile\n{\n\"corpse_impacts\" \"1\"\n\"inherit\" \"projectile_blaster\"\n"
		"\"spawnclass\" \"idProjectile\"\n\"model\" \"models/jk2/rocket_projectile.lwo\"\n"
		"\"model_tracer\" \"\"\n\"fx_fly\" \"\"\n\"snd_tracer\" \"\"\n"
		"\"def_damage\" \"rocket_damage\"\n\"def_splash_damage\" \"rocket_damage\"\n"
		"\"speed\" \"900\"\n\"gravity\" \"0\"\n\"mass\" \"10\"\n"
		"\"mins\" \"-3 -3 -3\"\n\"maxs\" \"3 3 3\"\n"
		"\"fuse\" \"10\"\n\"detonate_on_fuse\" \"0\"\n"
		"\"detonate_on_world\" \"1\"\n\"detonate_on_actor\" \"1\"\n\"bounce_count\" \"0\"\n"
		"\"snd_fly\" \"rocket_flight\"\n\"snd_explode\" \"rocket_impact\"\n"
		"\"fx_impact\" \"\"\n\"detonate_fx_only\" \"1\"\n"
		"\"fx_detonate\" \"effects/explosions/surface/medium.fx\"\n"
		"\"mtr_light_shader\" \"lights/defaultPointLight\"\n\"light_radius\" \"125\"\n"
		"\"light_color\" \"1 1 0.5\"\n}\n"
		"entityDef rocket_guided\n{\n\"inherit\" \"rocket_projectile\"\n"
		"\"spawnclass\" \"idGuidedProjectile\"\n\"speed\" \"450\"\n"
		"\"turn_max\" \"160\"\n\"min_dist\" \"128\"\n}\n"
		"entityDef rocket_damage\n{\n\"impact_push\" \"300\"\n\"blast_push\" \"1800\"\n\"damage\" "
		"\"100\"\n\"radius\" \"160\"\n"
		"\"noDifficultyScale\" \"1\"\n}\n";
	if ( success && PublishGeneratedFile( defPath, definition, sizeof( definition ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported native JK2 player rocket launcher bundle\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: player rocket launcher export failed" );
}

static void ExportJK2PlayerDEMP2( const char *base ) {
	if ( fileSystem->ReadFile( "def/player_rocket.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-player-rocket before the DEMP2 bundle" );
		return;
	}
	const idStr definition	 = "def/player_demp2.def";
	const idStr soundPath	 = "sound/player_demp2.sndshd";
	const idStr materialPath = "materials/jk2/demp2.mtr";
	const idStr impactPath	 = "effects/jk2/demp2_impact.fx";
	const idStr pulsePath	 = "effects/jk2/demp2_pulse.fx";
	const idStr worldPath	 = "models/jk2/demp2_world.md5mesh";
	const idStr outputs[]	 = { definition, soundPath, materialPath, impactPath, pulsePath, worldPath };
	for ( const idStr &path : outputs ) {
		if ( !RefreshFileSlotAvailable( path ) ) {
			common->Warning( "jkxQ3Convert: player DEMP2 bundle already exists: %s", path.c_str( ) );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	bool		  success = ExportJK2TaggedWeaponView( base, JK2_VIEW_DEMP2, &owned );
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, "models/weapons2/demp2/demp2_w.glm", "*default", "demp2_world", NULL, NULL, "-", 0.0f,
						false, &owned );
		success = owned.Num( ) > before;
	}

	struct dempImage_t {
		const char *source;
		const char *target;
		const char *layer;
	};

	const dempImage_t images[] = { { "gfx/misc/lightningflash.jpg", "textures/jk2/demp2_flash.jpg", "flash" },
								   { "gfx/effects/whiteflare.jpg", "textures/jk2/demp2_flare.jpg", "flare" },
								   { "gfx/misc/blueline.jpg", "textures/jk2/demp2_arc.jpg", "arc" },
								   { "gfx/exp/xelecimpact1.jpg", "textures/jk2/demp2_impact.jpg", "impact" },
								   { "gfx/hud/w_icon_demp2.tga", "textures/jk2/demp2_icon.tga", NULL } };
	idStr			  materials;
	for ( const dempImage_t &image : images ) {
		if ( !success ) {
			break;
		}
		assetReference_t	  source;
		idList<unsigned char> bytes;
		success = assets.Find( image.source, source ) && assets.Read( source, bytes, 512u * 1024u ) &&
				  PublishGeneratedFile( image.target, bytes.Ptr( ), bytes.Num( ) );
		if ( success ) {
			owned.Append( image.target );
			if ( image.layer != NULL ) {
				materials += va( "jkx/demp2/%s\n{\ntranslucent\nnoShadows\ntwoSided\n"
								 "{\nblend add\nmap %s\nclamp\ncolored\n}\n}\n",
								 image.layer, image.target );
			}
		}
	}

	struct dempCue_t {
		const char *source;
		const char *name;
	};

	const dempCue_t cues[] = {
		{ "sound/weapons/demp2/fire.mp3", "fire" },		   { "sound/weapons/demp2/altfire.mp3", "alt_fire" },
		{ "sound/weapons/demp2/altcharge.mp3", "charge" }, { "sound/weapons/demp2/hitwall.mp3", "hit" },
		{ "sound/weapons/demp2/select.mp3", "select" },	   { "sound/weapons/w_pkup.wav", "pickup" } };
	idStr	 sounds;
	uint64_t outputBudget = 4u * 1024u * 1024u;
	uint64_t workBudget	  = bspSettings_t( ).maximumReferences;
	for ( const dempCue_t &cue : cues ) {
		if ( !success ) {
			break;
		}
		const idStr		 sample = va( "sound/jk2/demp2_%s.wav", cue.name );
		assetReference_t source;
		success = ResolveIcarusSound( assets, cue.source, source ) &&
				  ExportResolvedSound( assets, source, sample, 512u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			owned.Append( sample );
			sounds += va( "demp2_%s\n{\n%s\n}\n", cue.name, sample.c_str( ) );
		}
	}
	// The retail projectile EFX uses two sprites and no mesh. Native additive
	// sprites retain those images; impact uses the first source animation frame.
	const char impact[] =
		"effect effects/jk2/demp2_impact\n{\nsize 64\nspawner \"impact\"\n{\ncount 1,1\nsprite\n{\n"
		"duration 0.35,0.35\nblend add\nmaterial \"jkx/demp2/impact\"\n"
		"start { size { point 20,20 } fade { point 1 } }\nend { size { point 42,42 } fade { point 0 } }\n}\n}\n}\n";
	const char pulse[] =
		"effect effects/jk2/demp2_pulse\n{\nsize 256\nspawner \"pulse\"\n{\ncount 1,1\nsprite\n{\n"
		"duration 0.30,0.30\nblend add\nmaterial \"jkx/demp2/flare\"\n"
		"start { size { point 32,32 } fade { point 1 } }\nend { size { point 160,160 } fade { point 0 } }\n}\n}\n}\n";
	const idStr		  textPaths[] = { soundPath, materialPath, impactPath, pulsePath };
	const char *const texts[]	  = { sounds.c_str( ), materials.c_str( ), impact, pulse };
	for ( int i = 0; success && i < 4; ++i ) {
		success = PublishGeneratedFile( textPaths[ i ], texts[ i ], strlen( texts[ i ] ) );
		if ( success ) {
			owned.Append( textPaths[ i ] );
		}
	}
	// weapons.dat: 8/10 base energy, 450/1200 ms. The native weapon owns
	// charge/cost policy. Projectile damage follows the historical JKX port.
	static const char decls[] =
		"model demp2_world_model\n{\nmesh models/jk2/demp2_world.md5mesh\n}\n"
		"entityDef player_kyle_demp2\n{\n\"inherit\" \"player_kyle_rocket\"\n"
		"\"def_weapon6\" \"weapon_demp2\"\n}\n"
		"entityDef demp2_view_style\n{\n\"viewoffset\" \"0 0 0\"\n}\n"
		"entityDef weapon_demp2\n{\n\"inherit\" \"weapon_blaster\"\n\"weaponclass\" \"jkxWeaponDEMP2\"\n"
		"\"model_view\" \"demp2_view_model\"\n\"model_view_strogg\" \"demp2_view_model\"\n"
		"\"model_world\" \"demp2_world_model\"\n\"joint_attach\" \"PST_ATTACHER\"\n"
		"\"joint_view_barrel\" \"tag_flash\"\n\"joint_view_flash\" \"tag_flash\"\n\"launchFromBarrel\" \"1\"\n"
		"\"def_viewStyle\" \"demp2_view_style\"\n\"def_viewStyle1\" \"demp2_view_style\"\n"
		"\"clipSize\" \"0\"\n\"ammoType\" \"\"\n\"ammoRequired\" \"0\"\n\"power_cell_ammo\" \"1\"\n"
		"\"zoomFov\" \"-1\"\n\"fireRate\" \"0.45\"\n\"altFireRate\" \"1.2\"\n"
		"\"def_projectile\" \"demp2_projectile\"\n\"def_altprojectile\" \"demp2_alt_projectile\"\n"
		"\"def_hitscan\" \"\"\n\"def_althitscan\" \"\"\n"
		"\"snd_fire\" \"demp2_fire\"\n\"snd_alt_fire\" \"demp2_alt_fire\"\n"
		"\"snd_charge\" \"demp2_charge\"\n\"snd_raise\" \"demp2_select\"\n"
		"\"inv_icon\" \"textures/jk2/demp2_icon\"\n\"inv_name\" \"#str_981121\"\n"
		"\"flashColor\" \"0.6 0.6 1 1\"\n\"flashRadius\" \"125\"\n\"flashTime\" \"0.05\"\n"
		"\"primary_flash_color\" \"0.6 0.6 1\"\n\"alt_flash_color\" \"0.55 0.8 1\"\n"
		"\"fx_muzzleflash\" \"\"\n\"fx_altmuzzleflash\" \"\"\n"
		"\"fx_muzzleflash_world\" \"\"\n\"fx_altmuzzleflash_world\" \"\"\n}\n"
		"entityDef item_demp2\n{\n\"weapon_physics\" \"1\"\n\"spawnclass\" \"idMoveableItem\"\n"
		"\"model\" \"models/jk2/demp2_world.md5mesh\"\n\"inv_weapon\" \"weapon_demp2\"\n"
		"\"inv_ammo_powercell\" \"50\"\n"
		"\"inv_icon\" \"textures/jk2/demp2_icon\"\n\"inv_name\" \"#str_981121\"\n"
		"\"mins\" \"-10 -10 -2\"\n\"maxs\" \"10 10 12\"\n\"triggerbounds\" \"32 32 24\"\n"
		"\"snd_acquire\" \"demp2_pickup\"\n\"spin\" \"0\"\n\"respawn\" \"0\"\n\"no_respawn\" \"1\"\n}\n"
		"entityDef demp2_projectile\n{\n\"corpse_impacts\" \"1\"\n\"inherit\" \"projectile_blaster\"\n"
		"\"spawnclass\" \"jkxBoltProjectile\"\n\"def_bolt\" \"demp2_bolt\"\n"
		"\"def_damage\" \"demp2_damage\"\n\"def_splash_damage\" \"\"\n"
		"\"velocity\" \"1800 0 0\"\n\"gravity\" \"0\"\n\"fuse\" \"10\"\n\"detonate_on_fuse\" \"0\"\n"
		"\"detonate_on_world\" \"1\"\n\"detonate_on_actor\" \"1\"\n\"shield_reflectable\" \"0\"\n"
		"\"model\" \"\"\n\"model_tracer\" \"\"\n\"fx_fly\" \"\"\n\"snd_fly\" \"\"\n\"snd_tracer\" \"\"\n"
		"\"fx_impact\" \"effects/jk2/demp2_impact.fx\"\n\"snd_explode\" \"demp2_hit\"\n"
		"\"mtr_light_shader\" \"lights/defaultPointLight\"\n\"light_radius\" \"48\"\n\"light_color\" \"0.6 0.6 1\"\n"
		"\"mins\" \"-2 -2 -2\"\n\"maxs\" \"2 2 2\"\n}\n"
		"entityDef demp2_alt_projectile\n{\n\"inherit\" \"demp2_projectile\"\n\"demp2_alt\" \"1\"\n"
		"\"def_bolt\" \"demp2_alt_bolt\"\n\"def_damage\" \"demp2_pulse_damage\"\n"
		"\"def_splash_damage\" \"demp2_pulse_damage\"\n\"light_radius\" \"96\"\n\"light_color\" \"0.55 0.8 1\"\n"
		"\"fx_impact\" \"effects/jk2/demp2_pulse.fx\"\n\"fx_detonate\" "
		"\"effects/jk2/demp2_pulse.fx\"\n}\n"
		"entityDef demp2_damage\n{\n\"impact_push\" \"300\"\n\"blast_push\" \"1800\"\n\"damage\" "
		"\"15\"\n\"noDifficultyScale\" \"1\"\n\"demp\" \"1\"\n}\n"
		"entityDef demp2_pulse_damage\n{\n\"inherit\" \"demp2_damage\"\n\"radius\" \"256\"\n}\n"
		"entityDef demp2_bolt\n{\n\"layers\" \"2\"\n"
		"\"layer0_sprite\" \"1\"\n\"layer0_extent\" \"0 0 8.5\"\n\"layer0_color\" \"0.85 0.85 1 1\"\n"
		"\"layer0_material\" \"jkx/demp2/flash\"\n"
		"\"layer1_sprite\" \"1\"\n\"layer1_extent\" \"0 0 22.5\"\n\"layer1_color\" \"0.15 0 0.4 1\"\n"
		"\"layer1_material\" \"jkx/demp2/flare\"\n}\n"
		"entityDef demp2_alt_bolt\n{\n\"inherit\" \"demp2_bolt\"\n\"layers\" \"3\"\n"
		"\"layer2_sprite\" \"1\"\n\"layer2_extent\" \"0 0 13\"\n\"layer2_color\" \"0.55 0.8 1 0.7\"\n"
		"\"layer2_material\" \"jkx/demp2/arc\"\n}\n";
	if ( success && PublishGeneratedFile( definition, decls, sizeof( decls ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported native JK2 player DEMP2 bundle\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: player DEMP2 export failed" );
}

static void ExportJK2PlayerThermal( const char *base ) {
	if ( fileSystem->ReadFile( "def/player_demp2.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-player-demp2 before the thermal bundle" );
		return;
	}
	const idStr definition	  = "def/player_thermal.def";
	const idStr soundsPath	  = "sound/player_thermal.sndshd";
	const idStr materialsPath = "materials/jk2/thermal.mtr";
	const idStr effectPath	  = "effects/jk2/thermal_explosion.fx";
	const idStr worldPath	  = "models/jk2/thermal_world.md5mesh";
	const idStr slots[]		  = { definition, soundsPath, materialsPath, effectPath, worldPath };
	for ( const idStr &slot : slots ) {
		if ( !RefreshFileSlotAvailable( slot ) ) {
			common->Warning( "jkxQ3Convert: thermal bundle output already exists: %s", slot.c_str( ) );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	bool		  success = ExportJK2TaggedWeaponView( base, JK2_VIEW_THERMAL, &owned );
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, "models/weapons2/thermal/thermal_w.glm", "*default", "thermal_world", NULL, NULL, "-",
						0.0f, false, &owned );
		success = owned.Num( ) > before;
	}
	if ( success ) {
		success = ExportStaticMd3( base, "models/weapons2/thermal/thermal_proj.md3", "thermal_projectile", &owned ) &&
				  ExportStaticMd3( base, "models/weapons2/thermal/thermal_pu.md3", "thermal_ammo", &owned );
	}

	struct thermalImage_t {
		const char *source;
		const char *name;
		const char *extension;
	};

	const thermalImage_t images[] = { { "gfx/misc/exp02_2.jpg", "fire", "jpg" },
									  { "gfx/misc/exp02_3.jpg", "fire2", "jpg" },
									  { "gfx/misc/steam.jpg", "smoke", "jpg" },
									  { "gfx/misc/shockwave.jpg", "shockwave", "jpg" },
									  { "gfx/hud/w_icon_thermal.tga", "icon", "tga" } };
	idStr				 materials;
	for ( const thermalImage_t &image : images ) {
		if ( !success ) {
			break;
		}
		const idStr			  output = va( "textures/jk2/thermal_%s.%s", image.name, image.extension );
		assetReference_t	  source;
		idList<unsigned char> bytes;
		success = assets.Find( image.source, source ) && assets.Read( source, bytes, 512u * 1024u ) &&
				  PublishGeneratedFile( output, bytes.Ptr( ), bytes.Num( ) );
		if ( success ) {
			owned.Append( output );
			if ( idStr::Cmp( image.name, "icon" ) != 0 ) {
				materials += va( "jkx/thermal/%s\n{\ntranslucent\nnoShadows\ntwoSided\n"
								 "{\nblend add\nmap %s\nclamp\ncolored\n}\n}\n",
								 image.name, output.c_str( ) );
			}
		}
	}

	struct thermalCue_t {
		const char *source;
		const char *name;
		bool		loop;
	};

	const thermalCue_t cues[] = { { "fire.mp3", "fire", false },	   { "charge.mp3", "charge", false },
								  { "select.mp3", "select", false },   { "explode.mp3", "explode", false },
								  { "bounce1.mp3", "bounce1", false }, { "bounce2.mp3", "bounce2", false },
								  { "thermloop.wav", "flight", true }, { "warning.mp3", "warning", false } };
	idStr			   sounds;
	uint64_t		   outputBudget = 8u * 1024u * 1024u;
	uint64_t		   workBudget	= bspSettings_t( ).maximumReferences;
	for ( const thermalCue_t &cue : cues ) {
		if ( !success ) {
			break;
		}
		const idStr		 sourceName = idStr( "sound/weapons/thermal/" ) + cue.source;
		const idStr		 sample		= va( "sound/jk2/thermal_%s.wav", cue.name );
		assetReference_t source;
		success = ResolveIcarusSound( assets, sourceName, source ) &&
				  ExportResolvedSound( assets, source, sample, 512u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			owned.Append( sample );
			sounds += va( "thermal_%s\n{\n%s%s\n}\n", cue.name, cue.loop ? "looping\n" : "", sample.c_str( ) );
		}
	}
	sounds += "thermal_bounce\n{\nsound/jk2/thermal_bounce1.wav\n"
			  "sound/jk2/thermal_bounce2.wav\n}\n";
	const char		  effect[]	  = "effect effects/jk2/thermal_explosion\n{\nsize 256\n"
									"spawner \"fire\"\n{\ncount 3,3\nsprite\n{\nduration 0.7,0.7\nblend add\n"
									"material \"jkx/thermal/fire\"\nstart { size { point 22,22 } fade { point 1 } }\n"
									"end { size { point 58,58 } fade { point 0 } }\n}\n}\n"
									"spawner \"smoke\"\n{\ncount 3,3\nsprite\n{\nduration 2,2\nblend add\n"
									"material \"jkx/thermal/smoke\"\nstart { size { point 8,8 } fade { point 0.5 } }\n"
									"end { size { point 64,64 } fade { point 0 } }\n}\n}\n"
									"spawner \"shockwave\"\n{\ncount 1,1\nsprite\n{\nduration 0.4,0.4\nblend add\n"
									"material \"jkx/thermal/shockwave\"\nstart { size { point 1,1 } fade { point 1 } }\n"
									"end { size { point 125,125 } fade { point 0 } }\n}\n}\n}\n";
	const idStr		  textPaths[] = { soundsPath, materialsPath, effectPath };
	const char *const texts[]	  = { sounds.c_str( ), materials.c_str( ), effect };
	for ( int i = 0; success && i < 3; ++i ) {
		success = PublishGeneratedFile( textPaths[ i ], texts[ i ], strlen( texts[ i ] ) );
		if ( success ) {
			owned.Append( textPaths[ i ] );
		}
	}
	// The native projectile is the historical bounded timed/contact approximation.
	// Raven's proximity arming and cylinder shockwave remain outside this asset stage.
	const char decls[] =
		"model thermal_world_model\n{\nmesh models/jk2/thermal_world.md5mesh\n}\n"
		"entityDef player_kyle_thermal\n{\n\"inherit\" \"player_kyle_demp2\"\n"
		"\"def_weapon9\" \"weapon_thermal\"\n}\n"
		"entityDef thermal_view_style\n{\n\"viewoffset\" \"0 0 0\"\n}\n"
		"entityDef weapon_thermal\n{\n\"inherit\" \"weapon_blaster\"\n\"weaponclass\" \"jkxWeaponThermal\"\n"
		"\"model_view\" \"thermal_view_model\"\n\"model_view_strogg\" \"thermal_view_model\"\n"
		"\"model_world\" \"thermal_world_model\"\n\"joint_attach\" \"PST_ATTACHER\"\n"
		"\"joint_view_barrel\" \"tag_flash\"\n\"joint_view_flash\" \"tag_flash\"\n\"launchFromBarrel\" \"1\"\n"
		"\"def_viewStyle\" \"thermal_view_style\"\n\"def_viewStyle1\" \"thermal_view_style\"\n"
		"\"clipSize\" \"0\"\n\"ammoType\" \"\"\n\"ammoRequired\" \"0\"\n\"thermal_ammo\" \"1\"\n\"zoomFov\" "
		"\"-1\"\n"
		"\"fireRate\" \"0.8\"\n\"altFireRate\" \"0.4\"\n\"def_hitscan\" \"\"\n\"def_althitscan\" \"\"\n"
		"\"def_projectile\" \"thermal_projectile\"\n\"def_altprojectile\" \"thermal_impact_projectile\"\n"
		"\"snd_fire\" \"thermal_fire\"\n\"snd_alt_fire\" \"thermal_fire\"\n"
		"\"snd_charge\" \"thermal_charge\"\n\"snd_raise\" \"thermal_select\"\n"
		"\"inv_icon\" \"textures/jk2/thermal_icon\"\n\"inv_name\" \"#str_981122\"\n"
		"\"flashRadius\" \"0\"\n\"fx_muzzleflash\" \"\"\n\"fx_altmuzzleflash\" \"\"\n"
		"\"fx_muzzleflash_world\" \"\"\n\"fx_altmuzzleflash_world\" \"\"\n}\n"
		"entityDef ammo_thermal\n{\n\"spawnclass\" \"idItem\"\n"
		"\"model\" \"models/jk2/thermal_ammo.lwo\"\n\"inv_ammo_thermal\" \"4\"\n"
		"\"inv_weapon\" \"weapon_thermal\"\n\"inv_name\" \"#str_981122\"\n"
		"\"mins\" \"-16 -16 0\"\n\"maxs\" \"16 16 16\"\n\"triggerbounds\" \"32 32 24\"\n"
		"\"spin\" \"0\"\n\"respawn\" \"0\"\n\"no_respawn\" \"1\"\n}\n"
		"entityDef weapon_thermal_pickup\n{\n\"inherit\" \"ammo_thermal\"\n"
		"\"model\" \"models/jk2/thermal_world.md5mesh\"\n\"inv_ammo_thermal\" \"50\"\n}\n"
		"entityDef thermal_projectile\n{\n\"corpse_impacts\" \"1\"\n\"inherit\" \"projectile_grenade\"\n"
		"\"spawnclass\" \"idProjectile\"\n\"model\" \"models/jk2/thermal_projectile.lwo\"\n"
		"\"speed\" \"900\"\n\"velocity\" \"900 0 0\"\n\"gravity\" \"1\"\n\"fuse\" \"3\"\n"
		"\"detonate_on_fuse\" \"1\"\n\"detonate_on_world\" \"0\"\n\"detonate_on_actor\" \"1\"\n"
		"\"bounce\" \"0.65\"\n\"bounce_count\" \"5\"\n\"mins\" \"-3 -3 -3\"\n\"maxs\" \"3 3 3\"\n"
		"\"def_damage\" \"thermal_damage\"\n\"def_splash_damage\" \"thermal_damage\"\n"
		"\"snd_fly\" \"thermal_flight\"\n\"snd_bounce\" \"thermal_bounce\"\n\"snd_explode\" "
		"\"thermal_explode\"\n"
		"\"fx_fly\" \"\"\n\"fx_impact\" \"\"\n\"detonate_fx_only\" \"1\"\n"
		"\"fx_detonate\" \"effects/explosions/surface/medium.fx\"\n}\n"
		"entityDef thermal_impact_projectile\n{\n\"inherit\" \"thermal_projectile\"\n"
		"\"thermal_alt\" \"1\"\n\"detonate_on_world\" \"1\"\n}\n"
		"entityDef thermal_damage\n{\n\"impact_push\" \"300\"\n\"blast_push\" \"1800\"\n\"damage\" "
		"\"90\"\n\"radius\" \"200\"\n\"noDifficultyScale\" \"1\"\n}\n";
	if ( success && PublishGeneratedFile( definition, decls, sizeof( decls ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported native JK2 player thermal detonator bundle\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: player thermal export failed" );
}

static void ExportJK2PlayerDisruptor( const char *base ) {
	if ( fileSystem->ReadFile( "def/player_bowcaster.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-player-bowcaster before the disruptor bundle" );
		return;
	}
	const idStr definition	 = "def/player_disruptor.def";
	const idStr soundPath	 = "sound/player_disruptor.sndshd";
	const idStr materialPath = "materials/jk2/disruptor.mtr";
	const idStr tracerPath	 = "effects/jk2/disruptor_tracer.fx";
	const idStr impactPath	 = "effects/jk2/disruptor_impact.fx";
	const idStr worldPath	 = "models/jk2/disruptor_world.md5mesh";
	const idStr outputs[]	 = { definition,
								 soundPath,
								 materialPath,
								 tracerPath,
								 impactPath,
								 worldPath,
								 "textures/jk2/disruptor_beam.jpg",
								 "textures/jk2/disruptor_impact.jpg",
								 "textures/jk2/disruptor_flash.jpg",
								 "textures/jk2/disruptor_icon.tga" };
	for ( const idStr &path : outputs ) {
		if ( !RefreshFileSlotAvailable( path ) ) {
			common->Warning( "jkxQ3Convert: disruptor bundle output already exists: %s", path.c_str( ) );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	bool		  success = ExportJK2TaggedWeaponView( base, JK2_VIEW_DISRUPTOR, &owned );
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, "models/weapons2/disruptor/disruptor_w.glm", "*default", "disruptor_world", NULL, NULL,
						"-", 0.0f, false, &owned );
		success = owned.Num( ) > before;
	}

	struct disruptorImage_t {
		const char *source;
		const char *name;
		const char *extension;
	};

	const disruptorImage_t images[] = { { "gfx/effects/sabers/orange_line.jpg", "beam", "jpg" },
										{ "gfx/effects/whiteflare.jpg", "impact", "jpg" },
										{ "gfx/effects/bryarfrontflash.jpg", "flash", "jpg" },
										{ "gfx/hud/w_icon_disruptor.tga", "icon", "tga" } };
	idStr				   materials;
	for ( const disruptorImage_t &image : images ) {
		if ( !success ) {
			break;
		}
		const idStr			  path = va( "textures/jk2/disruptor_%s.%s", image.name, image.extension );
		assetReference_t	  source;
		idList<unsigned char> bytes;
		success = assets.Find( image.source, source ) && assets.Read( source, bytes, 512u * 1024u ) &&
				  PublishGeneratedFile( path, bytes.Ptr( ), bytes.Num( ) );
		if ( success ) {
			owned.Append( path );
			if ( idStr::Cmp( image.name, "icon" ) != 0 ) {
				materials += va( "jkx/disruptor/%s\n{\ntranslucent\nnoShadows\ntwoSided\n"
								 "{\nblend add\nmap %s\nclamp\ncolored\n}\n}\n",
								 image.name, path.c_str( ) );
			}
		}
	}

	struct disruptorCue_t {
		const char *source;
		const char *name;
		bool		loop;
	};

	const disruptorCue_t cues[] = { { "fire.mp3", "fire", false },		   { "alt_fire.mp3", "alt_fire", false },
									{ "altcharge.mp3", "charge", false },  { "select.mp3", "select", false },
									{ "hit_wall.mp3", "hit", false },	   { "zoomstart.mp3", "zoom_start", false },
									{ "zoomloop.wav", "zoom_loop", true }, { "zoomend.mp3", "zoom_end", false } };
	idStr				 sounds;
	uint64_t			 outputBudget = 8u * 1024u * 1024u;
	uint64_t			 workBudget	  = bspSettings_t( ).maximumReferences;
	for ( const disruptorCue_t &cue : cues ) {
		if ( !success ) {
			break;
		}
		const idStr		 sourceName = idStr( "sound/weapons/disruptor/" ) + cue.source;
		const idStr		 sample		= va( "sound/jk2/disruptor_%s.wav", cue.name );
		assetReference_t source;
		success = ResolveIcarusSound( assets, sourceName, source ) &&
				  ExportResolvedSound( assets, source, sample, 512u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			owned.Append( sample );
			sounds += va( "disruptor_%s\n{\n%s%s\n}\n", cue.name, cue.loop ? "looping\n" : "", sample.c_str( ) );
		}
	}
	// Historical Arsenal uses an orange line. Native BSE binds its length to the hitscan endpoint.
	const char tracer[] = "effect effects/jk2/disruptor_tracer\n{\nsize 3\n"
						  "spawner \"beam\"\n{\ncount 1,1\nlocked\nline\n{\nduration 0.12,0.12\nblend add\n"
						  "material \"jkx/disruptor/beam\"\nstart { size { point 2 } tint { point 1,1,1 } "
						  "length { line 0,0,0,0,0,0 useEndOrigin } }\n"
						  "motion { fade { envelope linear } length { envelope linear } }\n}\n}\n}\n";
	const char impact[] =
		"effect effects/jk2/disruptor_impact\n{\nsize 32\n"
		"sound \"impact_audio\" { soundShader \"disruptor_hit\" }\n"
		"spawner \"impact\"\n{\ncount 1,1\nsprite\n{\nduration 0.3,0.3\nblend add\n"
		"material \"jkx/disruptor/impact\"\nstart { size { point 12,12 } tint { point 1,0.3,0.1 } fade { point 1 } }\n"
		"motion { size { envelope linear } fade { envelope linear } }\n"
		"end { size { point 3,3 } fade { point 0 } }\n}\n}\n}\n";
	const idStr		  textPaths[] = { soundPath, materialPath, tracerPath, impactPath };
	const char *const texts[]	  = { sounds.c_str( ), materials.c_str( ), tracer, impact };
	for ( int i = 0; success && i < 4; ++i ) {
		success = PublishGeneratedFile( textPaths[ i ], texts[ i ], strlen( texts[ i ] ) );
		if ( success ) {
			owned.Append( textPaths[ i ] );
		}
	}
	const char decls[] =
		"model disruptor_world_model\n{\nmesh models/jk2/disruptor_world.md5mesh\n}\n"
		"entityDef player_kyle_disruptor\n{\n\"inherit\" \"player_kyle_bowcaster\"\n"
		"\"def_weapon3\" \"weapon_disruptor\"\n}\n"
		"entityDef disruptor_view_style\n{\n\"viewoffset\" \"0 0 0\"\n}\n"
		"entityDef weapon_disruptor\n{\n\"inherit\" \"weapon_blaster\"\n\"weaponclass\" \"jkxWeaponDisruptor\"\n"
		"\"disruptor\" \"1\"\n\"power_cell_ammo\" \"1\"\n"
		"\"model_view\" \"disruptor_view_model\"\n\"model_view_strogg\" \"disruptor_view_model\"\n"
		"\"model_world\" \"disruptor_world_model\"\n\"joint_attach\" \"PST_ATTACHER\"\n"
		"\"joint_view_barrel\" \"tag_flash\"\n\"joint_view_flash\" \"tag_flash\"\n\"launchFromBarrel\" \"0\"\n"
		"\"def_viewStyle\" \"disruptor_view_style\"\n\"def_viewStyle1\" \"disruptor_view_style\"\n"
		"\"clipSize\" \"0\"\n\"ammoType\" \"\"\n\"ammoRequired\" \"0\"\n\"zoomFov\" \"30\"\n"
		"\"fireRate\" \"0.6\"\n\"altFireRate\" \"1.3\"\n"
		"\"def_hitscan\" \"disruptor_hitscan\"\n\"def_althitscan\" \"disruptor_alt_hitscan\"\n"
		"\"def_projectile\" \"\"\n\"def_altprojectile\" \"\"\n"
		"\"snd_fire\" \"disruptor_fire\"\n\"snd_alt_fire\" \"disruptor_alt_fire\"\n"
		"\"snd_charge\" \"disruptor_charge\"\n\"snd_raise\" \"disruptor_select\"\n"
		"\"snd_zoomin\" \"disruptor_zoom_start\"\n\"snd_zoomout\" \"disruptor_zoom_end\"\n"
		"\"inv_icon\" \"textures/jk2/disruptor_icon\"\n\"inv_name\" \"#str_981124\"\n"
		"\"flashRadius\" \"64\"\n\"flashColor\" \"1 0.7 0.2\"\n"
		"\"primary_flash_color\" \"1 0.7 0.2\"\n\"alt_flash_color\" \"1 0.7 0.2\"\n"
		"\"mtr_flashShader\" \"jkx/disruptor/flash\"\n"
		"\"fx_muzzleflash\" \"\"\n\"fx_altmuzzleflash\" \"\"\n"
		"\"fx_muzzleflash_world\" \"\"\n\"fx_altmuzzleflash_world\" \"\"\n}\n"
		"entityDef weapon_disruptor_pickup\n{\n\"spawnclass\" \"idItem\"\n"
		"\"model\" \"models/jk2/disruptor_world.md5mesh\"\n\"inv_weapon\" \"weapon_disruptor\"\n"
		"\"inv_ammo_powercell\" \"50\"\n\"inv_name\" \"#str_981124\"\n"
		"\"inv_icon\" \"textures/jk2/disruptor_icon\"\n"
		"\"mins\" \"-10 -10 -2\"\n\"maxs\" \"10 10 12\"\n\"triggerbounds\" \"32 32 24\"\n"
		"\"spin\" \"0\"\n\"respawn\" \"0\"\n\"no_respawn\" \"1\"\n}\n"
		"entityDef disruptor_hitscan\n{\n\"impact_push\" \"300\"\n\"def_damage\" \"disruptor_damage\"\n"
		"\"range\" \"8192\"\n\"penetrate\" \"0\"\n\"trace_size\" \"0\"\n"
		"\"tracerchance\" \"1\"\n\"fx_tracer\" \"effects/jk2/disruptor_tracer.fx\"\n"
		"\"fx_impact\" \"effects/jk2/disruptor_impact.fx\"\n}\n"
		"entityDef disruptor_alt_hitscan\n{\n\"inherit\" \"disruptor_hitscan\"\n"
		"\"def_damage\" \"disruptor_alt_damage\"\n}\n"
		"entityDef disruptor_damage\n{\n\"impact_push\" \"300\"\n\"blast_push\" \"1800\"\n\"damage\" "
		"\"14\"\n\"noDifficultyScale\" \"1\"\n}\n"
		"entityDef disruptor_alt_damage\n{\n\"impact_push\" \"300\"\n\"blast_push\" \"1800\"\n\"damage\" "
		"\"12\"\n\"noDifficultyScale\" \"1\"\n}\n";
	if ( success && PublishGeneratedFile( definition, decls, sizeof( decls ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported native JK2 player disruptor bundle\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: player disruptor export failed" );
}

static void ExportJK2PlayerDeployable( const char *base, bool pack ) {
	const char *name	 = pack ? "detpack" : "tripmine";
	const char *previous = pack ? "tripmine" : "disruptor";
	if ( fileSystem->ReadFile( va( "def/player_%s.def", previous ), NULL ) <= 0 ||
		 fileSystem->ReadFile( "effects/jk2/thermal_explosion.fx", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-player-%s before the %s bundle", previous, name );
		return;
	}
	const idStr definition	 = va( "def/player_%s.def", name );
	const idStr soundPath	 = va( "sound/player_%s.sndshd", name );
	const idStr materialPath = va( "materials/jk2/%s.mtr", name );
	const idStr iconPath	 = va( "textures/jk2/%s_icon.tga", name );
	const idStr worldPath	 = va( "models/jk2/%s_world.md5mesh", name );
	const idStr deployedPath = va( "models/jk2/%s_deployed.lwo", name );
	const idStr outputs[]	 = { definition, soundPath, materialPath, iconPath, worldPath, deployedPath };
	for ( const idStr &path : outputs ) {
		if ( !RefreshFileSlotAvailable( path ) ) {
			common->Warning( "jkxQ3Convert: %s bundle output already exists: %s", name, path.c_str( ) );
			return;
		}
	}
	if ( !pack && !RefreshFileSlotAvailable( "textures/jk2/tripmine_beam.jpg" ) ) {
		common->Warning( "jkxQ3Convert: tripmine beam output already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	bool		  success = ExportJK2TaggedWeaponView( base, pack ? JK2_VIEW_DETPACK : JK2_VIEW_TRIPMINE, &owned );
	const char	 *worldSource =
		pack ? "models/weapons2/detpack/det_pack_w.glm" : "models/weapons2/laser_trap/laser_trap_w.glm";
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, worldSource, "*default", va( "%s_world", name ), NULL, NULL, "-", 0.0f, false, &owned );
		success = owned.Num( ) > before;
	}
	if ( success ) {
		const int before = owned.Num( );
		const char *projectileSource = pack ? "models/weapons2/detpack/det_pack_proj.glm" : worldSource;
		// idProjectile has no animator. Export the rigid projectile as a static model.
		ExportSkeletal( base, projectileSource, "*default", va( "%s_deployed", name ), NULL, NULL, "-", 0.0f, false,
						&owned, NULL, NULL, NULL, 1, true );
		success = owned.Num( ) > before;
	}
	if ( success ) {
		success = ExportStaticMd3(
			base, pack ? "models/weapons2/detpack/det_pack_pu.md3" : "models/weapons2/laser_trap/laser_trap_pu.md3",
			va( "%s_ammo", name ), &owned );
	}
	assetReference_t	  source;
	idList<unsigned char> bytes;
	if ( success ) {
		success = assets.Find( va( "gfx/hud/w_icon_%s.tga", name ), source ) &&
				  assets.Read( source, bytes, 512u * 1024u ) &&
				  PublishGeneratedFile( iconPath, bytes.Ptr( ), bytes.Num( ) );
		if ( success ) {
			owned.Append( iconPath );
		}
	}
	idStr materials;
	if ( success && !pack ) {
		const idStr beamPath = "textures/jk2/tripmine_beam.jpg";
		success = assets.Find( "gfx/misc/whiteline2.jpg", source ) && assets.Read( source, bytes, 512u * 1024u ) &&
				  PublishGeneratedFile( beamPath, bytes.Ptr( ), bytes.Num( ) );
		if ( success ) {
			owned.Append( beamPath );
			materials = "jkx/tripmine/beam\n{\ntranslucent\nnoShadows\ntwoSided\n"
						"{\nblend add\nmap textures/jk2/tripmine_beam.jpg\nzeroclamp\n"
						"rotate 0.25\ncenterScale 0, 1\nred 0\ngreen 0\nblue 0.12\n}\n"
						"{\nblend add\nmap textures/jk2/tripmine_beam.jpg\nzeroclamp\n"
						"rotate 0.25\ncenterScale 0, 10\nred 0.05\ngreen 0.05\nblue 0.15\n}\n}\n";
		}
	}
	// Both icons receive native GUI materials; no game-world emission is added.
	materials += va( "textures/jk2/%s_icon\n{\nnoShadows\n{\nblend blend\nmap %s\n}\n}\n", name, iconPath.c_str( ) );

	struct deployCue_t {
		const char *source;
		const char *alias;
		bool		loop;
	};

	const deployCue_t cues[] = { { "fire.mp3", "fire", false },		  { "stick.mp3", "stick", false },
								 { "warning.mp3", "warning", false }, { "select.mp3", "select", false },
								 { "explode.mp3", "explode", false }, { "hum_loop.wav", "hum", true } };
	idStr			  sounds;
	uint64_t		  outputBudget = 8u * 1024u * 1024u;
	uint64_t		  workBudget   = bspSettings_t( ).maximumReferences;
	for ( int i = 0; success && i < ( pack ? 5 : 6 ); ++i ) {
		const deployCue_t &cue		  = cues[ i ];
		const char		  *directory  = pack || i == 3 || i == 4 ? "detpack" : "laser_trap";
		const idStr		   sourceName = va( "sound/weapons/%s/%s", directory, cue.source );
		const idStr		   sample	  = va( "sound/jk2/%s_%s.wav", name, cue.alias );
		success = ResolveIcarusSound( assets, sourceName, source ) &&
				  ExportResolvedSound( assets, source, sample, 512u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			owned.Append( sample );
			sounds += va( "%s_%s\n{\n%s%s\n}\n", name, cue.alias, cue.loop ? "looping\n" : "", sample.c_str( ) );
		}
	}
	const idStr		  textPaths[] = { soundPath, materialPath };
	const char *const texts[]	  = { sounds.c_str( ), materials.c_str( ) };
	for ( int i = 0; success && i < 2; ++i ) {
		success = PublishGeneratedFile( textPaths[ i ], texts[ i ], strlen( texts[ i ] ) );
		if ( success ) {
			owned.Append( textPaths[ i ] );
		}
	}
	const int slot	= pack ? 11 : 10;
	const int label = pack ? 981126 : 981125;
	idStr	  declarations = va( "model %s_world_model\n{\nmesh models/jk2/%s_world.md5mesh\n}\n", name, name );
	declarations += va( "entityDef player_kyle_%s\n{\n\"inherit\" \"player_kyle_%s\"\n"
						"\"def_weapon%d\" \"weapon_%s\"\n}\n",
						name, previous, slot, name );
	declarations += va( "entityDef %s_view_style\n{\n\"viewoffset\" \"0 0 0\"\n}\n", name );
	declarations += va( "entityDef weapon_%s\n{\n\"inherit\" \"weapon_blaster\"\n"
						"\"weaponclass\" \"%s\"\n\"%s_ammo\" \"1\"\n"
						"\"model_view\" \"%s_view_model\"\n\"model_view_strogg\" \"%s_view_model\"\n"
						"\"model_world\" \"%s_world_model\"\n\"joint_attach\" \"PST_ATTACHER\"\n"
						"\"joint_view_barrel\" \"tag_flash\"\n\"joint_view_flash\" \"tag_flash\"\n"
						"\"def_viewStyle\" \"%s_view_style\"\n\"def_viewStyle1\" \"%s_view_style\"\n"
						"\"clipSize\" \"0\"\n\"ammoType\" \"\"\n\"ammoRequired\" \"0\"\n\"zoomFov\" \"-1\"\n"
						"\"fireRate\" \"0.8\"\n\"altFireRate\" \"0.4\"\n\"def_hitscan\" \"\"\n\"def_althitscan\" \"\"\n"
						"\"def_projectile\" \"%s_projectile\"\n\"def_altprojectile\" \"%s_%s\"\n"
						"\"snd_fire\" \"%s_fire\"\n\"snd_alt_fire\" \"%s_fire\"\n\"snd_raise\" \"%s_select\"\n"
						"\"inv_icon\" \"textures/jk2/%s_icon\"\n\"inv_name\" \"#str_%d\"\n"
						"\"flashRadius\" \"0\"\n\"fx_muzzleflash\" \"\"\n\"fx_altmuzzleflash\" \"\"\n"
						"\"fx_muzzleflash_world\" \"\"\n\"fx_altmuzzleflash_world\" \"\"\n}\n",
						name, pack ? "jkxWeaponDetPack" : "jkxWeaponTripMine", name, name, name, name, name, name, name,
						name, pack ? "projectile" : "proximity_projectile", name, name, name, name, label );
	declarations += va( "entityDef ammo_%s\n{\n\"spawnclass\" \"idItem\"\n"
						"\"model\" \"models/jk2/%s_ammo.lwo\"\n\"inv_ammo_%s\" \"3\"\n"
						"\"inv_weapon\" \"weapon_%s\"\n\"inv_name\" \"#str_%d\"\n"
						"\"mins\" \"-8 -8 0\"\n\"maxs\" \"8 8 16\"\n\"triggerbounds\" \"32 32 24\"\n"
						"\"spin\" \"0\"\n\"respawn\" \"0\"\n\"no_respawn\" \"1\"\n}\n",
						name, name, name, name, label );
	declarations += va( "entityDef weapon_%s_pickup\n{\n\"inherit\" \"ammo_%s\"\n"
						"\"model\" \"models/jk2/%s_world.md5mesh\"\n\"inv_ammo_%s\" \"50\"\n}\n",
						name, name, name, name );
	declarations += va( "entityDef %s_projectile\n{\n\"corpse_impacts\" \"1\"\n\"inherit\" \"projectile_grenade\"\n"
						"\"spawnclass\" \"jkxDeployedCharge\"\n\"deploy\" \"%d\"\n"
						"\"model\" \"models/jk2/%s_deployed.lwo\"\n\"speed\" \"%d\"\n\"velocity\" \"%d 0 0\"\n"
						"\"gravity\" \"%s\"\n\"fuse\" \"300\"\n\"detonate_on_fuse\" \"0\"\n"
						"\"detonate_on_world\" \"0\"\n\"detonate_on_actor\" \"1\"\n\"detonate_on_death\" \"1\"\n"
						"\"health\" \"5\"\n\"mins\" \"-3 -3 -3\"\n\"maxs\" \"3 3 3\"\n"
						"\"def_damage\" \"%s_damage\"\n\"def_splash_damage\" \"%s_damage\"\n"
						"\"snd_explode\" \"%s_explode\"\n\"snd_bounce\" \"%s_stick\"\n\"snd_fly\" \"\"\n"
						"\"fx_fly\" \"\"\n\"fx_impact\" \"\"\n\"detonate_fx_only\" \"1\"\n"
						"\"fx_detonate\" \"effects/explosions/surface/medium.fx\"\n"
						"\"mtr_trip_beam\" \"jkx/tripmine/beam\"\n}\n",
						name, pack ? 2 : 1, name, pack ? 500 : 250, pack ? 500 : 250, pack ? "1" : "0.750469043", name,
						name, name, name );
	if ( !pack ) {
		declarations += "entityDef tripmine_proximity_projectile\n{\n\"inherit\" "
						"\"tripmine_projectile\"\n\"proximity\" \"1\"\n}\n";
	}
	declarations += va( "entityDef %s_damage\n{\n\"impact_push\" \"300\"\n\"blast_push\" "
						"\"1800\"\n\"damage\" \"100\"\n\"radius\" \"200\"\n\"noDifficultyScale\" \"1\"\n}\n",
						name );
	if ( success && PublishGeneratedFile( definition, declarations.c_str( ), declarations.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported native JK2 player %s bundle\n", name );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: player %s export failed", name );
}

static void ExportJK2ArsenalPickups( const char *base ) {
	const char *const dependencies[] = {
		"def/player_repeater.def",	"def/player_flechette.def", "def/player_rocket.def",
		"def/player_demp2.def",		"def/player_thermal.def",	"def/player_bowcaster.def",
		"def/player_disruptor.def", "def/player_tripmine.def",	"def/player_detpack.def",
		"def/player_baton.def",		"def/e11_player.def",		"sound/jk2/e11_player_pickup.wav" };
	for ( const char *dependency : dependencies ) {
		if ( fileSystem->ReadFile( dependency, NULL ) <= 0 ) {
			common->Warning( "jkxQ3Convert: arsenal pickup dependency is missing: %s", dependency );
			return;
		}
	}
	const idStr output		 = "def/arsenal_pickups.def";
	const idStr iconPath	 = "textures/jk2/arsenal_rockets_icon.tga";
	const idStr materialPath = "materials/jk2/arsenal_pickups.mtr";
	const idStr paths[]		 = { output, iconPath, materialPath, "models/jk2/arsenal_rockets.lwo" };
	for ( const idStr &path : paths ) {
		if ( !RefreshFileSlotAvailable( path ) ) {
			common->Warning( "jkxQ3Convert: arsenal pickup output already exists: %s", path.c_str( ) );
			return;
		}
	}
	idList<idStr>		  owned;
	bool				  success = ExportStaticMd3( base, "models/items/rockets.md3", "arsenal_rockets", &owned );
	assetSet_t			  assets;
	assetReference_t	  source;
	idList<unsigned char> bytes;
	if ( success ) {
		success = OpenSources( base, assets ) && assets.Find( "gfx/hud/rockets.tga", source ) &&
				  assets.Read( source, bytes, 512u * 1024u ) &&
				  PublishGeneratedFile( iconPath, bytes.Ptr( ), bytes.Num( ) );
		if ( success ) {
			owned.Append( iconPath );
		}
	}
	const char material[] = "textures/jk2/arsenal_rockets_icon\n{\nnoShadows\n"
							"{\nblend blend\nmap textures/jk2/arsenal_rockets_icon.tga\n}\n}\n";
	if ( success && PublishGeneratedFile( materialPath, material, sizeof( material ) - 1 ) ) {
		owned.Append( materialPath );
	} else {
		success = false;
	}

	struct pickup_t {
		const char *name;
		const char *model;
		const char *pool;
		int			label;
	};

	const pickup_t missing[] = { { "bowcaster", "bowcaster", "powercell", 981123 },
								 { "repeater", "repeater", "metal_bolts", 981118 },
								 { "flechette", "flechette", "metal_bolts", 981119 },
								 { "rocket", "rocket", "rocketlauncher", 981120 } };
	idStr		   declarations;
	for ( const pickup_t &pickup : missing ) {
		declarations += va( "entityDef weapon_%s_pickup\n{\n\"spawnclass\" \"idItem\"\n"
							"\"model\" \"models/jk2/%s_world.md5mesh\"\n\"inv_weapon\" \"weapon_%s\"\n"
							"\"inv_ammo_%s\" \"50\"\n\"inv_name\" \"#str_%d\"\n"
							"\"inv_icon\" \"textures/jk2/%s_icon\"\n\"snd_acquire\" \"e11_player_pickup\"\n"
							"\"mins\" \"-10 -10 -2\"\n\"maxs\" \"10 10 12\"\n\"triggerbounds\" \"32 32 24\"\n"
							"\"spin\" \"0\"\n\"respawn\" \"0\"\n\"no_respawn\" \"1\"\n}\n",
							pickup.name, pickup.model, pickup.name, pickup.pool, pickup.label, pickup.name );
	}
	declarations +=
		"entityDef ammo_rockets\n{\n\"spawnclass\" \"idItem\"\n"
		"\"model\" \"models/jk2/arsenal_rockets.lwo\"\n\"inv_ammo_rocketlauncher\" \"3\"\n"
		"\"inv_icon\" \"textures/jk2/arsenal_rockets_icon\"\n\"inv_name\" \"#str_981120\"\n"
		"\"mins\" \"-8 -8 0\"\n\"maxs\" \"8 8 16\"\n\"triggerbounds\" \"32 32 24\"\n"
		"\"snd_acquire\" \"e11_player_pickup\"\n\"spin\" \"0\"\n\"respawn\" \"0\"\n\"no_respawn\" \"1\"\n}\n";

	struct sourcePickup_t {
		const char *name;
		const char *parent;
		int			slot;
		int			count;
		bool		ammoOnly;
	};

	// Historical commit1b7f5a605 admitted these ten weapon and four ammunition classes.
	// Source aliases isolate adapted pickup behavior from qualified dropped-item classes.
	const sourcePickup_t aliases[] = { { "weapon_disruptor", "weapon_disruptor_pickup", 3, 50, false },
									   { "weapon_bowcaster", "weapon_bowcaster_pickup", 4, 50, false },
									   { "weapon_repeater", "weapon_repeater_pickup", 5, 50, false },
									   { "weapon_demp2", "item_demp2", 6, 50, false },
									   { "weapon_flechette", "weapon_flechette_pickup", 7, 50, false },
									   { "weapon_rocket", "weapon_rocket_pickup", 8, 50, false },
									   { "weapon_thermal", "weapon_thermal_pickup", 9, 50, false },
									   { "weapon_tripmine", "weapon_tripmine_pickup", 10, 50, false },
									   { "weapon_detpack", "weapon_detpack_pickup", 11, 50, false },
									   { "weapon_baton", "item_baton", 12, 50, false },
									   { "ammo_rockets", "ammo_rockets", 8, 3, true },
									   { "ammo_thermal", "ammo_thermal", 9, 4, true },
									   { "ammo_tripmine", "ammo_tripmine", 10, 3, true },
									   { "ammo_detpack", "ammo_detpack", 11, 3, true } };
	for ( const sourcePickup_t &alias : aliases ) {
		declarations += va( "entityDef source_%s\n{\n\"inherit\" \"%s\"\n"
							"\"spawnclass\" \"jkxArsenalPickup\"\n\"arsenal_slot\" \"%d\"\n"
							"\"arsenal_ammo_only\" \"%d\"\n\"count\" \"%d\"\n"
							"\"spin\" \"0\"\n\"respawn\" \"0\"\n\"no_respawn\" \"1\"\n}\n",
							alias.name, alias.parent, alias.slot, alias.ammoOnly ? 1 : 0, alias.count );
	}
	if ( success && PublishGeneratedFile( output, declarations.c_str( ), declarations.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported 14 JK2 source arsenal pickup aliases and native rocket ammunition\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: source arsenal pickup export failed" );
}

static void ExportJK2PlayerFlechette( const char *base ) {
	const idStr defPath		 = "def/player_flechette.def";
	const idStr soundPath	 = "sound/player_flechette.sndshd";
	const idStr materialPath = "materials/jk2/flechette.mtr";
	const idStr effectPath	 = "effects/jk2/flechette_blast.fx";
	if ( fileSystem->ReadFile( "def/player_repeater.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-player-repeater before the flechette bundle" );
		return;
	}
	const idStr outputPaths[] = { defPath, soundPath, materialPath, effectPath };
	for ( const idStr &path : outputPaths ) {
		if ( fileSystem->ReadFile( path, NULL ) >= 0 || fileSystem->ReadFile( path + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: player flechette bundle already exists: %s", path.c_str( ) );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	bool		  success = ExportJK2TaggedWeaponView( base, JK2_VIEW_FLECHETTE, &owned );
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, "models/weapons2/golan_arms/golan_arms_w.glm", "*default", "flechette_world", NULL, NULL,
						"-", 0.0f, false, &owned );
		success =
			owned.Num( ) > before &&
			ExportStaticMd3( base, "models/weapons2/golan_arms/projectilemain.md3", "flechette_pellet", &owned ) &&
			ExportStaticMd3( base, "models/weapons2/golan_arms/projectile.md3", "flechette_grenade", &owned );
	}
	const char *const imageSources[] = { "gfx/effects/whiteglow.jpg", "gfx/hud/w_icon_flechette.tga" };
	const char *const imageOutputs[] = { "textures/jk2/flechette_glow.jpg", "textures/jk2/flechette_icon.tga" };
	for ( int i = 0; success && i < 2; ++i ) {
		assetReference_t	  source;
		idList<unsigned char> bytes;
		success = assets.Find( imageSources[ i ], source ) && assets.Read( source, bytes, 512u * 1024u ) &&
				  PublishGeneratedFile( imageOutputs[ i ], bytes.Ptr( ), bytes.Num( ) );
		if ( success ) {
			owned.Append( imageOutputs[ i ] );
		}
	}
	const char *const sources[] = { "fire.mp3",		 "alt_fire.mp3",   "ricochet1.wav",
									"ricochet2.wav", "shot_death.mp3", "select.mp3" };
	const char *const cues[]	= { "fire", "alt_fire", "ricochet1", "ricochet2", "explode", "select" };
	idStr			  sounds;
	uint64_t		  outputBudget = 4u * 1024u * 1024u;
	uint64_t		  workBudget   = bspSettings_t( ).maximumReferences;
	for ( int i = 0; success && i < 6; ++i ) {
		const idStr		 name	= "sound/weapons/flechette/" + idStr( sources[ i ] );
		const idStr		 sample = va( "sound/jk2/flechette_%s.wav", cues[ i ] );
		assetReference_t source;
		success = ResolveIcarusSound( assets, name, source ) &&
				  ExportResolvedSound( assets, source, sample, 512u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			owned.Append( sample );
			if ( i < 2 || i > 3 ) {
				sounds += va( "flechette_%s\n{\n%s\n}\n", cues[ i ], sample.c_str( ) );
			}
		}
	}
	sounds += "flechette_ricochet\n{\nsound/jk2/flechette_ricochet1.wav\n"
			  "sound/jk2/flechette_ricochet2.wav\n}\n";
	const char		  materials[]	= "jkx/flechette/glow\n{\ntranslucent\nnoShadows\ntwoSided\n"
									  "{\nblend add\nmap textures/jk2/flechette_glow.jpg\nclamp\ncolored\n}\n}\n";
	const char		  effect[]		= "effect effects/jk2/flechette_blast\n{\nsize 128\n"
									  "spawner \"flash\"\n{\ncount 1,1\nsprite\n{\nduration 0.25,0.25\nblend add\n"
									  "material \"jkx/flechette/glow\"\nstart { size { point 28,28 } fade { point 1 } }\n"
									  "end { size { point 80,80 } fade { point 0 } }\n}\n}\n}\n";
	const idStr textPaths[]	  = { soundPath, materialPath, effectPath };
	const char *const texts[] = { sounds.c_str( ), materials, effect };
	for ( int i = 0; success && i < 3; ++i ) {
		success = PublishGeneratedFile( textPaths[ i ], texts[ i ], strlen( texts[ i ] ) );
		if ( success ) {
			owned.Append( textPaths[ i ] );
		}
	}

	// The retail SP weapons.dat and g_weapon.cpp define one shared reserve,
	// six primary pellets and a pair of timed secondary grenades.
	const char definition[] =
		"model flechette_world_model\n{\nmesh models/jk2/flechette_world.md5mesh\n}\n"
		"entityDef flechette_view_style\n{\n\"viewoffset\" \"0 0 0\"\n}\n"
		"entityDef player_kyle_flechette\n{\n\"inherit\" \"player_kyle_repeater\"\n"
		"\"def_weapon7\" \"weapon_flechette\"\n}\n"
		"entityDef weapon_flechette\n{\n\"inherit\" \"weapon_repeater\"\n"
		"\"weaponclass\" \"jkxWeaponFlechette\"\n\"flechette\" \"1\"\n"
		"\"model_view\" \"flechette_view_model\"\n\"model_view_strogg\" \"flechette_view_model\"\n"
		"\"model_world\" \"flechette_world_model\"\n"
		"\"def_viewStyle\" \"flechette_view_style\"\n\"def_viewStyle1\" \"flechette_view_style\"\n"
		"\"fireRate\" \"0.55\"\n\"altFireRate\" \"0.4\"\n"
		"\"def_projectile\" \"flechette_pellet\"\n\"def_altprojectile\" \"flechette_grenade\"\n"
		"\"snd_fire\" \"flechette_fire\"\n\"snd_alt_fire\" \"flechette_alt_fire\"\n"
		"\"snd_raise\" \"flechette_select\"\n\"inv_icon\" \"textures/jk2/flechette_icon\"\n"
		"\"inv_name\" \"#str_981119\"\n"
		"\"flashColor\" \"1 0.55 0.2 1\"\n\"primary_flash_color\" \"1 0.55 0.2\"\n"
		"\"alt_flash_color\" \"1 0.55 0.2\"\n}\n"
		"entityDef flechette_pellet\n{\n\"inherit\" \"repeater_primary_projectile\"\n"
		"\"def_bolt\" \"flechette_bolt\"\n\"flechette_pellet\" \"1\"\n"
		"\"model\" \"models/jk2/flechette_pellet.lwo\"\n"
		"\"def_damage\" \"flechette_pellet_damage\"\n"
		"\"velocity\" \"3500 0 0\"\n\"gravity\" \"0\"\n"
		"\"bounce\" \"0.25\"\n\"bounce_count\" \"2\"\n"
		"\"detonate_on_world\" \"0\"\n\"detonate_on_actor\" \"1\"\n"
		"\"snd_ricochet\" \"flechette_ricochet\"\n\"snd_explode\" \"\"\n"
		"\"light_radius\" \"24\"\n\"light_color\" \"1 0.55 0.2\"\n}\n"
		"entityDef flechette_grenade\n{\n\"corpse_impacts\" \"1\"\n\"inherit\" \"projectile_blaster\"\n"
		"\"spawnclass\" \"idProjectile\"\n\"flechette_grenade\" \"1\"\n"
		"\"model\" \"models/jk2/flechette_grenade.lwo\"\n"
		"\"model_tracer\" \"\"\n\"fx_fly\" \"\"\n\"snd_fly\" \"\"\n"
		"\"def_damage\" \"flechette_grenade_damage\"\n\"def_splash_damage\" \"flechette_grenade_damage\"\n"
		"\"velocity\" \"950 0 0\"\n\"gravity\" \"0.750469043\"\n\"mass\" \"4\"\n"
		"\"mins\" \"-3 -3 -3\"\n\"maxs\" \"3 3 3\"\n"
		"\"bounce\" \"0.5\"\n\"bounce_count\" \"-1\"\n"
		"\"detonate_on_world\" \"0\"\n\"detonate_on_actor\" \"1\"\n\"detonate_on_fuse\" \"1\"\n"
		"\"fuse\" \"1.5\"\n\"fuse_random\" \"2\"\n"
		"\"snd_ricochet\" \"flechette_ricochet\"\n\"snd_explode\" \"flechette_explode\"\n"
		"\"fx_impact\" \"\"\n\"detonate_fx_only\" \"1\"\n"
		"\"fx_detonate\" \"effects/explosions/surface/medium.fx\"\n}\n"
		"entityDef flechette_pellet_damage\n{\n\"impact_push\" \"300\"\n\"blast_push\" "
		"\"1800\"\n\"damage\" \"15\"\n\"noDifficultyScale\" \"1\"\n}\n"
		"entityDef flechette_grenade_damage\n{\n\"impact_push\" \"300\"\n\"blast_push\" "
		"\"1800\"\n\"damage\" \"20\"\n\"radius\" \"128\"\n"
		"\"noDifficultyScale\" \"1\"\n}\n"
		"entityDef flechette_bolt\n{\n\"layers\" \"1\"\n"
		"\"layer0_sprite\" \"1\"\n\"layer0_extent\" \"0 0 4\"\n\"layer0_color\" \"1 0.55 0.2 0.55\"\n"
		"\"layer0_material\" \"jkx/flechette/glow\"\n}\n";
	if ( success && PublishGeneratedFile( defPath, definition, sizeof( definition ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported native JK2 player Golan Arms flechette bundle\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: player flechette export failed" );
}

static void ConvertWithNamespace( const idCmdArgs &args ) {
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-post-hall-explosions" ) == 0 ) {
		ExportJK2PostHallExplosions( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) >= 2 && idStr::Icmp( args.Argv( 1 ), "grid-sample" ) == 0 ) {
		if ( args.Argc( ) != 8 && ( args.Argc( ) != 9 || idStr::Icmp( args.Argv( 8 ), "neighbors" ) != 0 ) ) {
			common->Printf( "jkxQ3Convert grid-sample <x> <y> <z> <nx> <ny> <nz> [neighbors]\n" );
			return;
		}
		idCmdArgs command;
		command.AppendArg( "rendererLightGridSample" );
		for ( int index = 2; index < args.Argc( ); ++index ) {
			command.AppendArg( args.Argv( index ) );
		}
		cmdSystem->BufferCommandArgs( CMD_EXEC_NOW, command );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-post-fuel-smoke" ) == 0 ) {
		ExportJK2PostFuelSmoke( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-thermal" ) == 0 ) {
		ExportJK2PlayerThermal( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-demp2" ) == 0 ) {
		ExportJK2PlayerDEMP2( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-rocket-view" ) == 0 ) {
		ExportJK2TaggedWeaponView( args.Argv( 2 ), JK2_VIEW_ROCKET );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-rocket" ) == 0 ) {
		ExportJK2PlayerRocket( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-flechette-view" ) == 0 ) {
		ExportJK2TaggedWeaponView( args.Argv( 2 ), JK2_VIEW_FLECHETTE );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-flechette" ) == 0 ) {
		ExportJK2PlayerFlechette( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-tripmine" ) == 0 ) {
		ExportJK2PlayerDeployable( args.Argv( 2 ), false );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-arsenal-pickups" ) == 0 ) {
		ExportJK2ArsenalPickups( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-detpack" ) == 0 ) {
		ExportJK2PlayerDeployable( args.Argv( 2 ), true );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-disruptor-view" ) == 0 ) {
		ExportJK2TaggedWeaponView( args.Argv( 2 ), JK2_VIEW_DISRUPTOR );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-disruptor" ) == 0 ) {
		ExportJK2PlayerDisruptor( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-bowcaster" ) == 0 ) {
		ExportJK2PlayerBowcaster( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-repeater-view" ) == 0 ) {
		ExportJK2TaggedWeaponView( args.Argv( 2 ), JK2_VIEW_REPEATER );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-repeater" ) == 0 ) {
		ExportJK2PlayerRepeater( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-baton-view" ) == 0 ) {
		ExportJK2TaggedWeaponView( args.Argv( 2 ), JK2_VIEW_BATON );
		return;
	}
	if ( args.Argc( ) == 3 || ( args.Argc( ) == 4 && idStr::Icmp( args.Argv( 3 ), "--definition-only" ) == 0 ) ) {
		const char *actors[] = { "luke",		  "tavion",			 "desann",		 "reborn",
								 "rebornacrobat", "rebornforceuser", "rebornfencer", "rebornboss" };
		for ( const char *actor : actors ) {
			if ( idStr::Icmp( args.Argv( 1 ), va( "jk2-%s", actor ) ) == 0 ) {
				ExportJK2Duelist( args.Argv( 2 ), actor, args.Argc( ) == 4 );
				return;
			}
		}
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-baton" ) == 0 ) {
		ExportJK2PlayerBaton( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-e11" ) == 0 ) {
		ExportJK2PlayerE11( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-e11-effects" ) == 0 ) {
		ExportJK2E11Effects( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-turret-effects" ) == 0 ) {
		ExportJK2TurretEffects( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-saber-contacts" ) == 0 ) {
		ExportJK2SaberContacts( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-saber" ) == 0 ) {
		ExportJK2PlayerSaber( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-saber-directions" ) == 0 ) {
		ExportJK2DirectionalSaber( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-saber-styles" ) == 0 ) {
		ExportJK2SaberStyles( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-kyle-presentation" ) == 0 ) {
		ExportJK2KylePresentation( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-weapon-presentation" ) == 0 ) {
		ExportJK2WeaponPresentation( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-bryar" ) == 0 ) {
		ExportJK2PlayerBryar( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-force-audio" ) == 0 ) {
		ExportJK2ForceAudio( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-humanoid-af" ) == 0 ) {
		ExportJK2HumanoidAF( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-score" ) == 0 ) {
		ExportJK2Score( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-security-cameras" ) == 0 ) {
		ExportJK2SecurityCameras( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-interrogator-media" ) == 0 ) {
		ExportJK2InterrogatorMedia( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-probe-media" ) == 0 ) {
		ExportJK2ProbeMedia( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-gonk" ) == 0 ) {
		ExportJK2Gonk( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-npc-footsteps" ) == 0 ) {
		ExportJK2NpcFootsteps( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-npc-voices" ) == 0 ) {
		ExportJK2NpcVoices( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-sentry-sounds" ) == 0 ) {
		ExportJK2SentrySounds( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-sentry-model" ) == 0 ) {
		ExportJK2SentryModel( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-mouse" ) == 0 ) {
		ExportJK2BaseMouse( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-post-core-beam" ) == 0 ) {
		ExportFixedBeamAsset( args.Argv( 2 ), true );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-force-lightning" ) == 0 ) {
		ExportForceLightningAsset( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "fixed-beam-assets" ) == 0 ) {
		ExportFixedBeamAsset( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-ceiling-turret" ) == 0 ) {
		ExportJK2BaseCeilingTurret( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-tube-effects" ) == 0 ) {
		ExportJK2BaseTubeEffects( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-post-fuel-jets" ) == 0 ) {
		ExportJK2PostFuelJets( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-post-hall-trail" ) == 0 ) {
		ExportJK2PostHallTrail( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-post-hall-steam" ) == 0 ) {
		ExportJK2PostHallSteam( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-coolant-steam" ) == 0 ) {
		ExportJK2BaseCoolantSteam( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-reticles" ) == 0 ) {
		ExportJK2Reticles( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-bacta" ) == 0 ) {
		ExportJK2Bacta( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-cargo-assets" ) == 0 ) {
		ExportJK2Cargo( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-rack-items" ) == 0 ) {
		ExportJK2RackItems( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-floor-stations" ) == 0 ) {
		ExportJK2FloorStations( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-shield-pickups" ) == 0 ) {
		ExportJK2ShieldPickups( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-tripmine" ) == 0 ) {
		ExportJK2BaseTripMine( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-cinematic-crystal" ) == 0 ) {
		idList<idStr> owned;
		if ( ExportStaticMd3( args.Argv( 2 ), "models/map_objects/cinematics/crystal2.md3", "base_cinematic_crystal",
							  &owned ) &&
			 !ExportStaticMd3( args.Argv( 2 ), "models/map_objects/cinematics/crystal3.md3", "base_desk_crystal" ) ) {
			for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
				if ( !fileSystem->RemoveFileChecked( owned[ i ].c_str( ) ) ) {
					common->Warning( "jkxQ3Convert: cannot remove failed crystal asset '%s'", owned[ i ].c_str( ) );
				}
			}
		}
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-cutter-machine" ) == 0 ) {
		idList<idStr> owned;
		if ( ExportStaticMd3( args.Argv( 2 ), "models/map_objects/kejim/cutter.md3", "base_cutter_machine", &owned ) &&
			 !ExportStaticMd3( args.Argv( 2 ), "models/map_objects/kejim/cutter_u1.md3",
							   "base_cutter_machine_used" ) ) {
			for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
				if ( !fileSystem->RemoveFileChecked( owned[ i ].c_str( ) ) ) {
					common->Warning( "jkxQ3Convert: cannot remove failed cutter asset '%s'", owned[ i ].c_str( ) );
				}
			}
		}
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-crystal-break" ) == 0 ) {
		ExportJK2CrystalBreak( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-generator" ) == 0 ) {
		ExportStaticMd3( args.Argv( 2 ), "models/map_objects/kejim/generator.md3", "base_generator" );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-post-radar-dish" ) == 0 ) {
		ExportStaticMd3( args.Argv( 2 ), "models/map_objects/kejim/dish.md3", "post_radar_dish" );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-post-generator-sparks" ) == 0 ) {
		ExportGeneratorSparks( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-post-generator" ) == 0 ) {
		ExportStaticMd3( args.Argv( 2 ), "models/map_objects/kejim/generator_big.md3", "post_generator" );
		ExportStaticMd3( args.Argv( 2 ), "models/map_objects/kejim/generator_big_d1.md3", "post_generator_wreck" );
		ExportGeneratorSparks( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-classic-datapad" ) == 0 ) {
		ExportClassicDatapad( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-classic-hud" ) == 0 ) {
		ExportClassicHud( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-light-amp-goggles" ) == 0 ) {
		ExportJK2LightAmpGoggles( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-turret-audio" ) == 0 ) {
		ExportJK2TurretAudio( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-bridge-crate" ) == 0 ) {
		ExportStaticMd3( args.Argv( 2 ), "models/map_objects/nar_shaddar/crate_xplode.md3", "base_bridge_crate" );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-crystal" ) == 0 ) {
		ExportStaticMd3( args.Argv( 2 ), "models/map_objects/kejim/inc_mod.md3", "base_cutter_crystal" );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-security" ) == 0 ) {
		ExportJK2BaseSecurity( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-e11-view" ) == 0 ) {
		ExportJK2TaggedWeaponView( args.Argv( 2 ), JK2_VIEW_E11 );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-bryar-view" ) == 0 ) {
		ExportJK2TaggedWeaponView( args.Argv( 2 ), JK2_VIEW_BRYAR );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-default-imperial" ) == 0 ) {
		ExportJK2DefaultImperial( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 2 && idStr::Icmp( args.Argv( 1 ), "jk2-post-booth" ) == 0 ) {
		ExportJK2PostBooth( );
		return;
	}
	if ( args.Argc( ) == 5 && idStr::Icmp( args.Argv( 1 ), "md3-model" ) == 0 ) {
		ExportStaticMd3( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-jan-gameplay" ) == 0 ) {
		ExportJK2JanGameplay( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-jan-crouch" ) == 0 ) {
		ExportJK2JanCrouch( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-jan-lift" ) == 0 ) {
		ExportJK2JanLift( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-jan-armed" ) == 0 ) {
		ExportJK2JanArmed( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-jan-booth" ) == 0 ) {
		ExportJK2JanBooth( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-lab-miners" ) == 0 ) {
		ExportJK2LabMiners( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-anatomical-stormtrooper" ) == 0 ) {
		ExportJK2AnatomicalStormtrooper( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-shuttle-guards" ) == 0 ) {
		ExportJK2ShuttleGuards( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-cinematic-hand-props" ) == 0 ) {
		ExportJK2CinematicHandProps( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-cinematic3-actors" ) == 0 ) {
		ExportJK2Cinematic3Actors( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-cinematic2-actors" ) == 0 ) {
		ExportJK2Cinematic2Actors( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-facial-poses" ) == 0 ) {
		ExportJK2FacePoses( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-gameplay-facial-poses" ) == 0 ) {
		ExportJK2FacePoses( args.Argv( 2 ), true );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-bridge-actors" ) == 0 ) {
		ExportJK2BridgeActors( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-crawl" ) == 0 ) {
		ExportJK2Crawl( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-objectives" ) == 0 ) {
		ExportJK2ObjectivePresentation( args.Argv( 2 ) );
		return;
	}
	if ( args.Argc( ) == 5 && idStr::Icmp( args.Argv( 1 ), "roq" ) == 0 ) {
		ExportRoq( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ) );
		return;
	}
	if ( idStr::Icmp( args.Argv( 1 ), "proc-area" ) == 0 &&
		 ( args.Argc( ) == 7 || ( args.Argc( ) == 8 && idStr::Icmp( args.Argv( 7 ), "bounds" ) == 0 ) ) ) {
		ProcAreaInfo( args );
		return;
	}
	if ( args.Argc( ) == 5 && idStr::Icmp( args.Argv( 1 ), "skeletal-tags" ) == 0 ) {
		ExportSkeletal( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ), NULL );
		return;
	}
	if ( ( args.Argc( ) == 6 || args.Argc( ) == 7 ) && idStr::Icmp( args.Argv( 1 ), "jk2-npc-animations" ) == 0 ) {
		const bool anatomical = args.Argc( ) == 7;
		if ( anatomical && idStr::Icmp( args.Argv( 6 ), "anatomical" ) != 0 ) {
			common->Warning( "jkxQ3Convert: expected anatomical NPC animation option" );
			return;
		}
		ExportSkeletal( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ), args.Argv( 5 ), NULL, NULL, NULL, 0.0f, false,
						NULL, NULL, NULL, NULL, 1, false, NULL, anatomical, true );
		return;
	}
	if ( ( args.Argc( ) == 7 || args.Argc( ) == 8 ) && idStr::Icmp( args.Argv( 1 ), "skeletal-skin" ) == 0 ) {
		const bool actorFill = args.Argc( ) == 8;
		if ( actorFill && idStr::Icmp( args.Argv( 7 ), "actor-fill" ) != 0 ) {
			common->Warning( "jkxQ3Convert: expected actor-fill skeletal skin option" );
			return;
		}
		ExportSkeletal( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ), args.Argv( 6 ), NULL, NULL, args.Argv( 5 ),
						0.0f, actorFill );
		return;
	}
	if ( ( args.Argc( ) == 7 || args.Argc( ) == 8 ) && idStr::Icmp( args.Argv( 1 ), "skeletal-clip" ) == 0 ) {
		const bool anatomical = args.Argc( ) == 8 && idStr::Icmp( args.Argv( 7 ), "anatomical" ) == 0;
		long speed = 0;
		if ( args.Argc( ) == 8 && !anatomical ) {
			const char *arg = args.Argv( 7 );
			char	   *end;
			speed = strtol( arg, &end, 10 );
			if ( end == arg || *end != '\0' || speed < 0 || speed > 2000 ) {
				common->Warning( "jkxQ3Convert: invalid skeletal root speed" );
				return;
			}
		}
		ExportSkeletal( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ), args.Argv( 5 ), NULL, args.Argv( 6 ), NULL,
						float( speed ), false, NULL, NULL, NULL, NULL, 1, false, NULL, anatomical );
		return;
	}
	if ( args.Argc( ) == 9 && idStr::Icmp( args.Argv( 1 ), "skeletal-anim" ) == 0 ) {
		int clip[ 3 ];
		for ( int i = 0; i < 3; ++i ) {
			const char *arg = args.Argv( 6 + i );
			char	   *end;
			const long	value = strtol( arg, &end, 10 );
			if ( end == arg || *end != '\0' || value < 0 || value > 100000 ) {
				common->Warning( "jkxQ3Convert: invalid skeletal animation range or rate" );
				return;
			}
			clip[ i ] = int( value );
		}
		ExportSkeletal( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ), args.Argv( 5 ), clip );
		return;
	}
	if ( args.Argc( ) == 6 && idStr::Icmp( args.Argv( 1 ), "skeletal-mesh" ) == 0 ) {
		ExportSkeletal( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ), args.Argv( 5 ) );
		return;
	}
	if ( args.Argc( ) == 5 && idStr::Icmp( args.Argv( 1 ), "sound" ) == 0 ) {
		ExportIcarusSound( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ) );
		return;
	}
	if ( args.Argc( ) == 5 && idStr::Icmp( args.Argv( 1 ), "icarus-translate" ) == 0 ) {
		IcarusTranslate( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ) );
		return;
	}
	if ( args.Argc( ) == 4 && idStr::Icmp( args.Argv( 1 ), "icarus-map-info" ) == 0 ) {
		IcarusMapInfo( args.Argv( 2 ), args.Argv( 3 ) );
		return;
	}
	if ( args.Argc( ) == 4 && idStr::Icmp( args.Argv( 1 ), "icarus-info" ) == 0 ) {
		IcarusInfo( args.Argv( 2 ), args.Argv( 3 ) );
		return;
	}
	if ( args.Argc( ) == 6 && idStr::Icmp( args.Argv( 1 ), "material" ) == 0 ) {
		ConvertMaterial( args );
		return;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "shader-info" ) == 0 ) {
		ShaderInfo( args );
		return;
	}
	if ( args.Argc( ) == 7 && idStr::Icmp( args.Argv( 1 ), "light-overlap" ) == 0 ) {
		MakeLightOverlapVariant( args );
		return;
	}
	const bool modelOnly = idStr::Icmp( args.Argv( 1 ), "model" ) == 0;
	const bool collision = idStr::Icmp( args.Argv( 1 ), "collision" ) == 0;
	const bool captionsOnly	   = idStr::Icmp( args.Argv( 1 ), "scene-captions" ) == 0;
	const bool scene		   = captionsOnly || idStr::Icmp( args.Argv( 1 ), "scene" ) == 0;
	const bool extract	 = idStr::Icmp( args.Argv( 1 ), "extract" ) == 0;
	const bool fogInfo	  = idStr::Icmp( args.Argv( 1 ), "fog-info" ) == 0;
	const bool lightsInfo = idStr::Icmp( args.Argv( 1 ), "lights-info" ) == 0;
	const bool gridInfo	   = idStr::Icmp( args.Argv( 1 ), "grid-info" ) == 0;
	const bool gridWrite   = idStr::Icmp( args.Argv( 1 ), "grid-write" ) == 0;
	const bool lightRefresh = idStr::Icmp( args.Argv( 1 ), "light-refresh" ) == 0;
	const bool layoutCheck	   = idStr::Icmp( args.Argv( 1 ), "light-layout-check" ) == 0;
	const bool recipeCheck	   = idStr::Icmp( args.Argv( 1 ), "light-layout-recipe-check" ) == 0;
	const bool recipeRefresh   = idStr::Icmp( args.Argv( 1 ), "light-layout-recipe-refresh" ) == 0;
	const bool layoutRefresh   = idStr::Icmp( args.Argv( 1 ), "light-layout-refresh" ) == 0;
	const bool surfaceRefresh  = idStr::Icmp( args.Argv( 1 ), "surface-refresh" ) == 0;
	const bool fixtureRefresh  = idStr::Icmp( args.Argv( 1 ), "fixture-refresh" ) == 0;
	const bool localAmbience   = idStr::Icmp( args.Argv( 1 ), "jk2-local-ambience" ) == 0;
	const int  argc		  = args.Argc( );
	const bool surfaceRefreshMovers =
		surfaceRefresh && argc > 6 && idStr::Icmp( args.Argv( argc - 1 ), "refresh-movers" ) == 0;
	const int  surfaceRefreshStaticEnd = argc - int( surfaceRefreshMovers );
	const bool surfaceRefreshStaticModels =
		surfaceRefresh && surfaceRefreshStaticEnd > 6 &&
		idStr::Icmp( args.Argv( surfaceRefreshStaticEnd - 1 ), "trim-static-models" ) == 0;
	const int  surfaceRefreshTriangleEnd = surfaceRefreshStaticEnd - int( surfaceRefreshStaticModels );
	const bool surfaceRefreshTriangles =
		surfaceRefresh && surfaceRefreshTriangleEnd > 6 &&
		idStr::Icmp( args.Argv( surfaceRefreshTriangleEnd - 1 ), "trim-world-triangles" ) == 0;
	const int  surfaceRefreshAreaEnd  = surfaceRefreshTriangleEnd - int( surfaceRefreshTriangles );
	const bool surfaceRefreshAreas	  = surfaceRefresh && surfaceRefreshAreaEnd > 6 &&
										idStr::Icmp( args.Argv( surfaceRefreshAreaEnd - 1 ), "trim-area-sides" ) == 0;
	const int  surfaceRefreshDepthEnd = surfaceRefreshAreaEnd - int( surfaceRefreshAreas );
	const bool surfaceRefreshDepth =
		surfaceRefresh && surfaceRefreshDepthEnd == 9 && idStr::Icmp( args.Argv( 6 ), "trim-depth" ) == 0;
	const bool refreshStaticModels =
		lightRefresh && argc > 5 && idStr::Icmp( args.Argv( argc - 1 ), "trim-static-models" ) == 0;
	const int  refreshTriangleEnd = argc - int( refreshStaticModels );
	const bool refreshTriangles	  = lightRefresh && refreshTriangleEnd > 6 &&
									idStr::Icmp( args.Argv( refreshTriangleEnd - 2 ), "trim-world-triangles" ) == 0;
	const int  refreshBakeEnd	  = refreshTriangleEnd - ( refreshTriangles ? 2 : 0 );
	const bool refreshBake =
		lightRefresh && refreshBakeEnd > 5 && idStr::Icmp( args.Argv( refreshBakeEnd - 1 ), "bake-only-points" ) == 0;
	const int  refreshGroupEnd = refreshBakeEnd - int( refreshBake );
	const bool refreshGroup =
		lightRefresh && refreshGroupEnd > 5 && idStr::Icmp( args.Argv( refreshGroupEnd - 1 ), "group-points" ) == 0;
	const int  refreshTrimEnd = refreshGroupEnd - int( refreshGroup );
	const bool refreshTrim = lightRefresh && refreshTrimEnd == 8 && idStr::Icmp( args.Argv( 5 ), "trim-lights" ) == 0;
	const bool skipProvisionalRamps =
		scene && argc >= 8 && idStr::Icmp( args.Argv( argc - 1 ), "skip-provisional-ramps" ) == 0;
	const int  sceneEnd = argc - int( skipProvisionalRamps );
	const bool sceneStaticModels =
		scene && sceneEnd >= 9 && idStr::Icmp( args.Argv( sceneEnd - 2 ), "trim-static-models" ) == 0;
	const int  staticArgc = sceneEnd - ( sceneStaticModels ? 2 : 0 );
	const bool trimWorldTriangles =
		scene && staticArgc >= 7 && idStr::Icmp( args.Argv( staticArgc - 1 ), "trim-world-triangles" ) == 0;
	const int  triangleArgc = trimWorldTriangles ? staticArgc - 1 : staticArgc;
	const bool baseExit =
		scene && triangleArgc >= 8 && idStr::Icmp( args.Argv( triangleArgc - 2 ), "jk2-next-base" ) == 0;
	const int  playerArgc = baseExit ? triangleArgc - 2 : triangleArgc;
	const char *playerDefinition = NULL;
	if ( scene && playerArgc >= 8 ) {
		const char *option = args.Argv( playerArgc - 1 );
		if ( idStr::Icmp( option, "jk2-player-kyle" ) == 0 ) {
			playerDefinition = "player_kyle";
		} else if ( idStr::Icmp( option, "jk2-player-e11" ) == 0 ) {
			playerDefinition = "player_bryar_e11";
		} else if ( idStr::Icmp( option, "jk2-player-bryar" ) == 0 ) {
			playerDefinition = "player_bryar";
		}
	}
	const int  optionArgc = playerArgc - int( playerDefinition != NULL );
	const bool areaTrim =
		scene && optionArgc >= 9 && idStr::Icmp( args.Argv( optionArgc - 3 ), "trim-area-sides" ) == 0;
	const int  areaArgc	   = areaTrim ? optionArgc - 3 : optionArgc;
	const bool explicitInline = scene && areaArgc >= 7 && idStr::Icmp( args.Argv( areaArgc - 1 ), "inline-world" ) == 0;
	const bool explicitStatic = scene && areaArgc >= 7 && idStr::Icmp( args.Argv( areaArgc - 1 ), "static-world" ) == 0;
	const int  worldArgc	  = areaArgc - int( explicitInline || explicitStatic );
	const bool emitRunners = scene && worldArgc >= 7 && idStr::Icmp( args.Argv( worldArgc - 1 ), "jk2-runners" ) == 0;
	const bool inlineWorld = explicitInline || ( emitRunners && !explicitStatic );
	const int  runnerArgc  = worldArgc - int( emitRunners );
	const bool bakeOnlyPoints =
		scene && runnerArgc >= 7 && idStr::Icmp( args.Argv( runnerArgc - 1 ), "bake-only-points" ) == 0;
	const int  bakeArgc		= bakeOnlyPoints ? runnerArgc - 1 : runnerArgc;
	const bool groupPoints	= scene && bakeArgc >= 7 && idStr::Icmp( args.Argv( bakeArgc - 1 ), "group-points" ) == 0;
	const int  sceneArgc	= groupPoints ? bakeArgc - 1 : bakeArgc;
	const bool emitSurfaces = scene && ( sceneArgc == 7 || sceneArgc == 10 ) &&
							  idStr::Icmp( args.Argv( sceneArgc - 1 ), "surface-lights" ) == 0;
	const bool trimOption	= scene && ( sceneArgc == 9 || ( sceneArgc == 10 && emitSurfaces ) );
	const bool trimBoth		= trimOption && idStr::Icmp( args.Argv( 6 ), "trim-lights" ) == 0;
	const bool trimPoints = trimBoth || ( trimOption && idStr::Icmp( args.Argv( 6 ), "trim-points" ) == 0 );
	const bool trimSpots	= trimBoth || ( trimOption && idStr::Icmp( args.Argv( 6 ), "trim-spots" ) == 0 );
	const bool validArgs =
		( ( !baseExit && playerDefinition == NULL ) || emitRunners ) && ( !sceneStaticModels || trimWorldTriangles ) &&
		( !skipProvisionalRamps || emitSurfaces ) && ( !trimWorldTriangles || trimPoints || trimSpots || areaTrim ) &&
		( trimPoints || trimSpots || ( ( modelOnly || collision || scene || extract || localAmbience ) && argc == 5 ) ||
		  ( scene && ( sceneArgc == 6 || ( sceneArgc == 7 && emitSurfaces ) ) ) || ( lightsInfo && argc == 3 ) ||
		  ( fogInfo && argc == 4 ) || ( gridInfo && argc == 6 ) || ( gridWrite && argc == 5 ) ||
		  ( layoutCheck && argc == 4 ) || ( recipeCheck && ( argc == 4 || argc == 5 ) ) ||
		  ( ( layoutRefresh || recipeRefresh || fixtureRefresh ) && argc == 6 ) ||
		  ( lightRefresh && ( refreshTrimEnd == 5 || refreshTrim ) &&
			( !( refreshStaticModels || refreshTriangles ) || refreshTrim ) ) ||
		  ( surfaceRefresh && ( surfaceRefreshDepthEnd == 6 || surfaceRefreshDepth ) &&
			( !surfaceRefreshTriangles || surfaceRefreshDepth || surfaceRefreshAreas ) &&
			( !surfaceRefreshStaticModels || ( surfaceRefreshTriangles && surfaceRefreshAreas ) ) ) );
	if ( !validArgs ) {
		common->Printf( "jkxQ3Convert [--namespace jk2|jk3|jkx] model|collision|scene <OS BSP path> <model index> "
						"<output stem>\n" );
		common->Printf(
			"jkxQ3Convert scene <OS BSP path> <model index> <output stem> <retail base directory> "
			"[trim-points|trim-spots|trim-lights <spacing> <reference depth>] [surface-lights] "
			"[group-points] [bake-only-points] [jk2-runners] [inline-world|static-world] [trim-area-sides <OS PROC "
			"path> <map geometry CRC>] [jk2-player-bryar|jk2-player-e11|jk2-player-kyle] [jk2-next-base <converted "
			"Base stem>] "
			"[trim-world-triangles "
			"[trim-static-models <reference map stem>]] [skip-provisional-ramps]\n" );
		common->Printf(
			"JK2 campaign scenes default to inline-world; static-world preserves the separate world model.\n" );
		common->Printf( "skip-provisional-ramps creates a topology pass for surface-refresh, not a final scene.\n" );
		common->Printf( "jkxQ3Convert extract <OS PK3 path> <logical member> <output stem>\n" );
		common->Printf( "jkxQ3Convert md3-model <retail base directory> <logical MD3 member> <output stem>\n" );
		common->Printf( "jkxQ3Convert shader-info <OS shader source path>\n" );
		common->Printf( "jkxQ3Convert sound <retail base directory> <logical sample> <output stem>\n" );
		common->Printf( "jkxQ3Convert jk2-local-ambience <OS BSP path> <retail base directory> <output stem>\n" );
		common->Printf( "jkxQ3Convert roq <retail base directory> <video member> <output stem>\n" );
		common->Printf( "jkxQ3Convert jk2-crawl <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-objectives <retail base directory>\n" );
		common->Printf( "jkxQ3Convert scene-captions <OS BSP path> 0 <scene stem> <retail base directory> jk2-runners "
						"[scene options]\n" );
		common->Printf( "jkxQ3Convert jk2-cinematic-hand-props <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-cinematic3-actors <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-cinematic2-actors <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-bridge-actors <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-facial-poses <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-shuttle-guards <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-anatomical-stormtrooper <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-base-lab-miners <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-base-security <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-e11-view <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-bryar-view <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-bryar <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-e11 <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-baton <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-baton-view <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-bowcaster <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-disruptor-view <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-disruptor <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-tripmine <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-detpack <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-arsenal-pickups <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-repeater-view <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-repeater <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-flechette-view <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-flechette <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-rocket-view <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-rocket <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-demp2 <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-thermal <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-e11-effects <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-turret-effects <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-kyle-presentation <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-saber <retail base directory>\n" );
		common->Printf(
			"jkxQ3Convert jk2-<duelist> <retail base directory> [--definition-only]\n"
			"  duelists: luke, tavion, desann, reborn, rebornacrobat, rebornforceuser, rebornfencer, rebornboss\n" );
		common->Printf( "jkxQ3Convert jk2-saber-contacts <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-saber-directions <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-saber-styles <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-default-imperial <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-post-booth\n" );
		common->Printf( "jkxQ3Convert jk2-base-mouse <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-base-crystal <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-base-generator <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-base-bridge-crate <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-base-crystal-break <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-post-hall-explosions <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-base-cutter-machine <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-base-cinematic-crystal <retail base directory>\n" );
		common->Printf( "jkxQ3Convert fixed-beam-assets <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-force-lightning <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-post-core-beam <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-base-ceiling-turret <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-sentry-model <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-interrogator-media <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-probe-media <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-gonk <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-security-cameras <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-score <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-humanoid-af <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-force-audio <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-sentry-sounds <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-npc-voices <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-npc-footsteps <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-bacta <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-reticles <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-shield-pickups <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-cargo-assets <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-rack-items <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-floor-stations <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-base-tripmine <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-base-tube-effects <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-base-coolant-steam <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-post-hall-steam <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-post-hall-trail <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-post-fuel-smoke <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-post-fuel-jets <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-jan-crouch <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-jan-lift <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-jan-gameplay <retail base directory>\n" );
		common->Printf(
			"jkxQ3Convert jk2-npc-animations <retail base directory> <GLM> <GLA> <native mesh stem> [anatomical]\n" );
		common->Printf( "jkxQ3Convert jk2-jan-armed <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-jan-booth <retail base directory>\n" );
		common->Printf(
			"jkxQ3Convert skeletal-clip <retail base directory> <GLM member> <GLA member> <output stem> <clip "
			"name> [root units/sec]\n" );
		common->Printf( "jkxQ3Convert skeletal-anim <retail base directory> <GLM member> <GLA member> <output stem> "
						"<first frame> <count> <fps>\n" );
		common->Printf( "jkxQ3Convert skeletal-skin <retail base directory> <GLM member> <GLA member|*default> <skin "
						"member|-> <output stem> [actor-fill]\n" );
		common->Printf( "jkxQ3Convert skeletal-tags <retail base directory> <GLM member> <GLA member|*default>\n" );
		common->Printf(
			"jkxQ3Convert skeletal-mesh <retail base directory> <GLM member> <GLA member|*default> <output stem>\n" );
		common->Printf( "jkxQ3Convert icarus-map-info <retail base directory> <logical BSP member>\n" );
		common->Printf( "jkxQ3Convert icarus-info <retail base directory> <logical IBI member>\n" );
		common->Printf( "jkxQ3Convert icarus-translate <retail base directory> <logical IBI member> <output stem>\n" );
		common->Printf( "jkxQ3Convert lights-info <OS BSP path>\n" );
		common->Printf( "jkxQ3Convert light-layout-check <retail JK2 ffa_bespin BSP path> <JSON profile path>\n" );
		common->Printf(
			"jkxQ3Convert light-overlap <fixture map stem> <output stem> <0-25> <on|off> <1|1/3|1/2|2/3>\n" );
		common->Printf( "jkxQ3Convert light-layout-recipe-check <retail JK2 ffa_bespin BSP path> <JSON recipe path> "
						"[receiver count]\n" );
		common->Printf( "jkxQ3Convert light-layout-refresh <retail JK2 ffa_bespin BSP path> <JSON profile path> <input "
						"stem> <output stem>\n" );
		common->Printf( "jkxQ3Convert light-layout-recipe-refresh <retail JK2 ffa_bespin BSP path> <JSON recipe path> "
						"<input stem> <output stem>\n" );
		common->Printf(
			"jkxQ3Convert fixture-refresh <OS BSP path> <input stem> <output stem> <retail base directory>\n" );
		common->Printf( "jkxQ3Convert surface-refresh <OS BSP path> <input stem> <output stem> <retail base directory> "
						"[trim-depth <spacing> <reference depth>] [trim-area-sides] [trim-world-triangles] "
						"[trim-static-models] [refresh-movers]\n" );
		common->Printf( "jkxQ3Convert light-refresh <OS BSP path> <input stem> <output stem> "
						"[trim-lights <spacing> <reference depth>] [group-points] [bake-only-points] "
						"[trim-world-triangles <retail base directory>] [trim-static-models]\n" );
		common->Printf( "jkxQ3Convert grid-info <OS BSP path> <x> <y> <z>\n" );
		common->Printf( "jkxQ3Convert grid-sample <x> <y> <z> <nx> <ny> <nz> [neighbors]\n" );
		common->Printf(
			"jkxQ3Convert grid-write <OS BSP path> <maps/q3convert/... without extension> <probe budget>\n" );
		common->Printf( "jkxQ3Convert proc-area <OS PROC path> <native map geometry CRC> <x> <y> <z> [bounds]\n" );
		common->Printf( "jkxQ3Convert fog-info <OS BSP path> <fog index>\n" );
		common->Printf(
			"jkxQ3Convert material <retail base directory> <shader member or -> <shader name> <output stem>\n" );
		common->Printf(
			"Writes converted assets under fs_savepath; source materials and gameplay require conversion.\n" );
		return;
	}
	if ( !lightsInfo && !fogInfo && !gridInfo && !gridWrite && !layoutCheck && !recipeCheck && !layoutRefresh &&
		 !recipeRefresh && !idGameDirPolicy::IsPortableSegment( args.Argv( 4 ) ) ) {
		common->Warning( "jkxQ3Convert: output stem must be one portable filename segment" );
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
			common->Warning( "jkxQ3Convert: cannot open source BSP '%s'", args.Argv( 2 ) );
			return;
		}
		const int length = input->Length( );
		if ( length < 152 || uint64_t( length ) + 65536 > settings.geometry.limits.memoryLimit ) {
			common->Warning( "jkxQ3Convert: source length is invalid or exceeds the working-memory budget" );
			return;
		}
		bytes.SetNum( length );
		int read = 0;
		while ( read < length ) {
			const int remaining = length - read;
			const int wanted	= remaining < 1048576 ? remaining : 1048576;
			const int received	= input->Read( bytes.Ptr( ) + read, wanted );
			if ( received <= 0 || received > wanted ) {
				common->Warning( "jkxQ3Convert: incomplete source BSP read" );
				return;
			}
			read += received;
		}
	}
	bspView_t bsp;
	if ( !bsp.Open( bytes.Ptr( ), bytes.Num( ), settings.geometry.limits ) ) {
		common->Warning( "jkxQ3Convert: %s (lump %d, record %d)", bspView_t::ErrorText( bsp.Diagnostic( ).error ),
						 bsp.Diagnostic( ).lump, bsp.Diagnostic( ).record );
		return;
	}
	if ( localAmbience ) {
		const char *stem   = args.Argv( 4 );
		const idStr output = idStr( "maps/q3convert/" ) + stem + ".ambience";
		if ( strlen( stem ) > 80 || fileSystem->ReadFile( output, NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: invalid or existing local ambience output '%s'", output.c_str( ) );
			return;
		}
		assetSet_t assets;
		idStr	   entitiesText;
		idStrList  owned;
		uint64_t   outputBudget = 32u * 1024u * 1024u;
		uint64_t   work			= settings.geometry.limits.maximumReferences;
		if ( !OpenSources( args.Argv( 3 ), assets ) ||
			 !ExportLocalAmbience( bsp, assets, stem, entitiesText, outputBudget, work, owned ) ||
			 uint64_t( entitiesText.Length( ) ) > outputBudget ||
			 !PublishGeneratedFile( output, entitiesText.c_str( ), entitiesText.Length( ) ) ) {
			for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
				fileSystem->RemoveFileChecked( owned[ i ] );
			}
			common->Warning( "jkxQ3Convert: local ambience export failed for '%s'", stem );
		}
		return;
	}
	if ( fixtureRefresh ) {
		RefreshFixtureLighting( args, bsp, bytes );
		return;
	}
	if ( surfaceRefresh ) {
		RefreshSurfaceLighting( args, bsp, bytes, surfaceRefreshDepth, surfaceRefreshAreas, surfaceRefreshTriangles,
								surfaceRefreshStaticModels, surfaceRefreshMovers );
		return;
	}
	if ( layoutCheck || recipeCheck || layoutRefresh || recipeRefresh ) {
		int receiverCount = recipeRefresh ? 4096 : 0;
		if ( recipeCheck && argc == 5 &&
			 ( !ModelIndex( args.Argv( 4 ), 8193, receiverCount ) || receiverCount == 0 ) ) {
			common->Warning( "jkxQ3Convert: Bespin receiver count must be between 1 and 8192" );
			return;
		}
		const bool publish = layoutRefresh || recipeRefresh;
		CheckBespinLightLayout( args.Argv( 3 ), bsp, bytes, settings.geometry.limits, publish ? args.Argv( 4 ) : NULL,
								publish ? args.Argv( 5 ) : NULL, recipeCheck || recipeRefresh, receiverCount );
		return;
	}
	if ( lightRefresh ) {
		RefreshRetainedLighting( args, bsp, bytes, refreshGroup, refreshBake, refreshTrim, refreshStaticModels,
								 refreshTriangles ? args.Argv( refreshTriangleEnd - 1 ) : NULL );
		return;
	}
	if ( gridWrite ) {
		WriteSourceAmbientGrid( args, bsp, bytes.Ptr( ), bytes.Num( ), settings.geometry.limits );
		return;
	}
	if ( gridInfo ) {
		double point[ 3 ];
		for ( int axis = 0; axis < 3; ++axis ) {
			const char *coordinate = args.Argv( axis + 3 );
			char	   *end;
			point[ axis ] = strtod( coordinate, &end );
			if ( end == coordinate || *end != '\0' ) {
				common->Warning( "jkxQ3Convert: expected finite source grid coordinates" );
				return;
			}
		}
		entityView_t	   entities;
		sourceGridView_t   grid;
		sourceGridSample_t sample;
		uint64_t		   remainingWork = settings.geometry.limits.maximumReferences;
		if ( !entities.Open( bsp ) || !grid.Open( bsp, entities, settings.geometry.limits, remainingWork ) ) {
			common->Warning( "jkxQ3Convert: source grid decode failed (entity error %d, grid error %d)",
							 int( entities.Diagnostic( ).error ), int( grid.Error( ) ) );
			return;
		}
		if ( !grid.Sample( point, sample ) ) {
			common->Warning( "jkxQ3Convert: cannot sample source grid at the supplied coordinates" );
			return;
		}
		const sourceGridLayout_t &layout = grid.Layout( );
		common->Printf( "jkxQ3Convert: source grid %d %d %d origin (%g %g %g) spacing (%g %g %g)\n",
						layout.dimensions[ 0 ], layout.dimensions[ 1 ], layout.dimensions[ 2 ], layout.origin[ 0 ],
						layout.origin[ 1 ], layout.origin[ 2 ], double( layout.spacing[ 0 ] ),
						double( layout.spacing[ 1 ] ), double( layout.spacing[ 2 ] ) );
		common->Printf( "jkxQ3Convert: source grid raw ambient (%.9f %.9f %.9f) direct (%.9f %.9f %.9f) weight %.9f\n",
						sample.ambient[ 0 ], sample.ambient[ 1 ], sample.ambient[ 2 ], sample.direct[ 0 ],
						sample.direct[ 1 ], sample.direct[ 2 ], sample.validWeight );
		return;
	}
	if ( fogInfo ) {
		int			index;
		fogVolume_t volume;
		if ( !ModelIndex( args.Argv( 3 ), bsp.RecordCount( LUMP_FOGS ), index ) ||
			 !DecodeFogVolume( bsp, index, volume ) ) {
			common->Warning( "jkxQ3Convert: invalid fog index or unsupported source fog brush layout" );
			return;
		}
		common->Printf( "jkxQ3Convert: fog %d shader '%s' brush %d visible side %d\n", index, volume.source.shader,
						volume.source.brush, volume.source.visibleSide );
		if ( volume.global ) {
			common->Printf( "jkxQ3Convert: global fog\n" );
		} else {
			common->Printf( "jkxQ3Convert: fog bounds (%g %g %g) (%g %g %g)\n", double( volume.bounds[ 0 ][ 0 ] ),
							double( volume.bounds[ 0 ][ 1 ] ), double( volume.bounds[ 0 ][ 2 ] ),
							double( volume.bounds[ 1 ][ 0 ] ), double( volume.bounds[ 1 ][ 1 ] ),
							double( volume.bounds[ 1 ][ 2 ] ) );
		}
		if ( volume.hasEntryPlane ) {
			common->Printf( "jkxQ3Convert: outward fog entry plane (%g %g %g) distance %g\n",
							double( volume.entryPlane.normal[ 0 ] ), double( volume.entryPlane.normal[ 1 ] ),
							double( volume.entryPlane.normal[ 2 ] ), double( volume.entryPlane.distance ) );
		}
		return;
	}
	if ( lightsInfo ) {
		entityView_t	   entities;
		retainedLightSet_t lights;
		if ( !entities.Open( bsp ) || !lights.Open( entities, uint64_t( bytes.Num( ) ) ) ) {
			common->Warning(
				"jkxQ3Convert: retained light decode failed (entity error %d, light error %d, source %d, target %d)",
				int( entities.Diagnostic( ).error ), int( lights.Diagnostic( ).error ),
				lights.Diagnostic( ).sourceEntity, lights.Diagnostic( ).targetEntity );
			return;
		}
		int spots		= 0;
		int zero		= 0;
		int startOff	= 0;
		int subtractive = 0;
		for ( int i = 0; i < lights.Count( ); ++i ) {
			spots += lights.Light( i )->targetEntity != -1 ? 1 : 0;
			zero += lights.Light( i )->zeroContribution ? 1 : 0;
			startOff += lights.Light( i )->startOff ? 1 : 0;
			subtractive += lights.Light( i )->subtractive ? 1 : 0;
		}
		common->Printf( "jkxQ3Convert: %d retained lights, %d targeted, %d zero-contribution, %d start-off, %d "
						"subtractive; no lights omitted or generated\n",
						lights.Count( ), spots, zero, startOff, subtractive );
		return;
	}
	int model;
	if ( !ModelIndex( args.Argv( 3 ), bsp.RecordCount( LUMP_MODELS ), model ) ) {
		common->Warning( "jkxQ3Convert: invalid source model index" );
		return;
	}
	if ( !modelOnly ) {
		if ( scene && argc >= 6 ) {
			lightRaySettings_t trim;
			if ( captionsOnly && !emitRunners ) {
				common->Warning( "jkxQ3Convert: scene-captions requires the original scene's jk2-runners options" );
				return;
			}
			if ( ( emitSurfaces || groupPoints || bakeOnlyPoints || emitRunners ) && model != 0 ) {
				common->Warning( "jkxQ3Convert: surface-lights, group-points and jk2-runners require world model 0" );
				return;
			}
			if ( trimPoints || trimSpots ) {
				char *spacingEnd;
				char *depthEnd;
				trim.spacing		= strtod( args.Argv( 7 ), &spacingEnd );
				trim.referenceDepth = strtod( args.Argv( 8 ), &depthEnd );
				if ( model != 0 || *spacingEnd != '\0' || *depthEnd != '\0' || PointTrimSegments( trim ) == 0 ) {
					common->Warning( "jkxQ3Convert: light trimming requires model 0 and a positive grid of at most 51 "
									 "segments per face" );
					return;
				}
			}
			if ( inlineWorld && model != 0 ) {
				common->Warning( "jkxQ3Convert: inline-world requires model 0" );
				return;
			}
			uint32_t projectorMapCRC = 0;
			if ( areaTrim ) {
				const char				*crc = args.Argv( optionArgc - 1 );
				char					*end;
				const unsigned long long parsed = strtoull( crc, &end, 10 );
				if ( model != 0 || *crc < '0' || *crc > '9' || *end != '\0' || parsed > UINT32_MAX ) {
					common->Warning(
						"jkxQ3Convert: area side fitting requires model 0 and an unsigned map geometry CRC" );
					return;
				}
				projectorMapCRC = uint32_t( parsed );
			}
			if ( trimWorldTriangles && model != 0 ) {
				common->Warning( "jkxQ3Convert: world triangle trimming requires model 0" );
				return;
			}
			idMapFile staticMap;
			uint64_t  staticMapBytes = 0;
			if ( sceneStaticModels &&
				 !ReadSceneStaticOccluders( args.Argv( sceneEnd - 1 ), bytes, staticMap, staticMapBytes ) ) {
				return;
			}
			ExportLitScene( bsp, bytes.Ptr( ), model, args.Argv( 4 ), args.Argv( 5 ), trimPoints ? &trim : NULL,
							trimSpots ? &trim : NULL, emitSurfaces, groupPoints, emitRunners,
							areaTrim ? args.Argv( optionArgc - 2 ) : NULL, projectorMapCRC, inlineWorld, bakeOnlyPoints,
							baseExit ? args.Argv( triangleArgc - 1 ) : NULL, trimWorldTriangles, NULL, false, NULL,
							sceneStaticModels ? &staticMap : NULL, staticMapBytes, NULL, playerDefinition,
							skipProvisionalRamps, args.Argv( 2 ), captionsOnly );
			return;
		}
		ExportMap( bsp, bytes.Ptr( ), model, args.Argv( 4 ), scene );
		return;
	}
	idStr output = outputNamespace.Assets( "models" );
	output += args.Argv( 4 );
	output += ".lwo";
	const idStr staged = output + ".pending";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( staged, NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: destination or pending output already exists; refusing to overwrite it" );
		return;
	}
	lwoReport_t report;
	bool		success = false;
	{
		idFileLocal destination( fileSystem->OpenFileWrite( staged ) );
		if ( static_cast<idFile *>( destination ) == NULL ) {
			common->Warning( "jkxQ3Convert: cannot create pending model output" );
			return;
		}
		success = WriteLwoModel( bsp, model, *static_cast<idFile *>( destination ), settings, report );
		if ( success ) {
			success = destination->Sync( );
		}
	}
	if ( !success || !fileSystem->PromoteFile( staged, output ) ) {
		fileSystem->RemoveFileChecked( staged );
		common->Warning( "jkxQ3Convert: model export failed (format %d, geometry %d, surface %d)", int( report.error ),
						 int( report.geometry.error ), report.geometry.sourceIndex );
		return;
	}
	common->Printf( "jkxQ3Convert: wrote %s (%u vertices, %u triangles, %d materials)\n", output.c_str( ),
					unsigned( report.vertices ), unsigned( report.triangles ), report.materials );
	common->Printf(
		"jkxQ3Convert: native model export only; materials, scene collision, visibility and campaign remain "
		"unqualified.\n" );
}

void Convert_f( const idCmdArgs &args ) {
	if ( args.Argc( ) >= 2 && idStr::Icmp( args.Argv( 1 ), "emission-mask" ) == 0 ) {
		if ( args.Argc( ) != 5 && args.Argc( ) != 7 ) {
			common->Printf( "jkxQ3Convert emission-mask <retail-base> <source-material> <textures/output.tga> "
							"[<finite-ramp.tga> \"uS uT uOffset vS vT vOffset\"]\n" );
			return;
		}
		float uv[ 2 ][ 3 ] = { };
		if ( args.Argc( ) == 7 ) {
			idLexer lexer;
			lexer.SetFlags( LEXFL_NOFATALERRORS );
			lexer.LoadMemory( args.Argv( 6 ), int( strlen( args.Argv( 6 ) ) ), "emission projection UV" );
			for ( int axis = 0; axis < 2; ++axis ) {
				for ( int term = 0; term < 3; ++term ) {
					uv[ axis ][ term ] = lexer.ParseFloat( );
				}
			}
			idToken extra;
			if ( lexer.HadError( ) || lexer.ReadToken( &extra ) ) {
				common->Warning( "jkxQ3Convert: expected exactly six projection UV coefficients" );
				return;
			}
		}
		if ( !ExportEmissionMask( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ),
								  args.Argc( ) == 7 ? args.Argv( 5 ) : NULL, uv ) ) {
			common->Warning( "jkxQ3Convert: emission mask export failed; no completed output published" );
		}
		return;
	}
	if ( args.Argc( ) < 2 || idStr::Cmp( args.Argv( 1 ), "--namespace" ) != 0 ) {
		ConvertWithNamespace( args );
		return;
	}

	const char *name = args.Argv( 2 );
	if ( args.Argc( ) < 4 ||
		 ( idStr::Cmp( name, "jk2" ) != 0 && idStr::Cmp( name, "jk3" ) != 0 && idStr::Cmp( name, "jkx" ) != 0 ) ) {
		common->Warning( "jkxQ3Convert: expected --namespace jk2, jk3 or jkx before the command" );
		return;
	}
	const char *command = args.Argv( 3 );
	const bool	scene	= idStr::Cmp( command, "scene" ) == 0 || idStr::Cmp( command, "scene-captions" ) == 0;
	if ( !scene && idStr::Cmp( command, "model" ) != 0 && idStr::Cmp( command, "collision" ) != 0 &&
		 idStr::Cmp( command, "material" ) != 0 && idStr::Cmp( command, "md3-model" ) != 0 &&
		 idStr::Cmp( command, "roq" ) != 0 && idStr::Cmp( command, "sound" ) != 0 &&
		 idStr::Cmp( command, "extract" ) != 0 && idStr::Cmp( command, "skeletal-mesh" ) != 0 &&
		 idStr::Cmp( command, "skeletal-skin" ) != 0 && idStr::Cmp( command, "skeletal-clip" ) != 0 &&
		 idStr::Cmp( command, "skeletal-anim" ) != 0 && idStr::Cmp( command, "surface-refresh" ) != 0 &&
		 idStr::Cmp( command, "light-refresh" ) != 0 && idStr::Cmp( command, "fixture-refresh" ) != 0 ) {
		common->Warning( "jkxQ3Convert: --namespace is not supported for '%s'", command );
		return;
	}
	for ( int i = 4; i < args.Argc( ); ++i ) {
		if ( idStr::Cmp( name, "jk2" ) != 0 && idStr::Cmpn( args.Argv( i ), "jk2-", 4 ) == 0 ) {
			common->Warning( "jkxQ3Convert: JK2 campaign options require the jk2 namespace" );
			return;
		}
	}

	idCmdArgs commandArgs;
	commandArgs.AppendArg( args.Argv( 0 ) );
	for ( int i = 3; i < args.Argc( ); ++i ) {
		commandArgs.AppendArg( args.Argv( i ) );
	}
	const outputNamespaceScope_t scope( name );
	ConvertWithNamespace( commandArgs );
}

} // namespace q3converter
