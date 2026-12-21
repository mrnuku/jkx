#include "Upscale.h"

#if defined( JKX_NCNN )
#include "../../idlib/CryptoHash.h"
#include "../../imagetools/ImageTools.h"
#include "Inference.h"

namespace jkxUpscale {
namespace {
struct ModelData {
	idList<byte> param;
	idList<byte> weights;
};

// Pin the exported payloads in tools/build/upscale/models.json before passing
// any bytes from the mounted PK4s to the ncnn graph and weight readers.
struct ModelReference {
	const char *name;
	int			paramSize;
	const char *paramHash;
	int			weightSize;
	const char *weightHash;
};

constexpr ModelReference models[] = {
	{ "span", 5835, "0b0568df5bb0b786458ce3e3b7ced081cc42b8f7a720ff525ce0008a6ad14796", 1705240,
	  "e792ec082b1bc0ba0f375a222a5df521bba9dfa62b8bf3535527e9d48a750434" },
	{ "normal", 5833, "3061da50035aaf4377991c59aa491078d4e64f0487d6d074063cd244ac4f662b", 1627300,
	  "a0de44ee33f27e8af70c0fb36444f5ea3481e3781a85dad2d3c3bd020e0c4e13" },
	{ "roughness", 5833, "3061da50035aaf4377991c59aa491078d4e64f0487d6d074063cd244ac4f662b", 1627300,
	  "80f80b9dd41b7a95d143ac2a88efef55eef265f8ba5e55585cc0a76fd0fe2d0f" },
	{ "v3", 22516, "6bd5a9176c3d9c03c4d49e2aa526f8e1e0cf8cac4e6f9e67041b0ce4f1ecf84e", 32887444,
	  "394270d71b34ee7993bf7919697691ef6bb44a7698a258b34015a4aeb06439c1" },
	{ "v4", 211342, "4cc46dec085ede151b9c870e5e7dec7486e8e7d04bc39f78b8c7d15c9b36b25d", 125511464,
	  "38ed32b5f2f7e8b3568f8fd4422cb45a382c465dcad5ed19e0f05dcc6823b2e5" },
};

idStr DigestText( const byte *digest ) {
	const char digits[] = "0123456789abcdef";
	idStr	   result;
	for ( int i = 0; i < idCrypto::SHA256_DIGEST_BYTES; i++ ) {
		result += digits[ digest[ i ] >> 4 ];
		result += digits[ digest[ i ] & 15 ];
	}
	return result;
}

bool ReadMember( const char *path, int size, const char *expected, idList<byte> &bytes, idCrypto::SHA256Stream &key ) {
	idFile *file = fileSystem->OpenFileReadFromPak( path, false );
	if ( !file ) {
		common->Warning( "Missing model in PK4 %s", path );
		return false;
	}
	if ( file->Length( ) == size ) {
		bytes.SetNum( size );
	}
	const bool ok = file->Length( ) == size && file->Read( bytes.Ptr( ), size ) == size;
	fileSystem->CloseFile( file );
	if ( !ok ) {
		common->Warning( "Invalid model member %s", path );
		return false;
	}
	byte digest[ idCrypto::SHA256_DIGEST_BYTES ];
	idCrypto::SHA256( bytes.Ptr( ), size, digest );
	if ( DigestText( digest ) != expected ) {
		common->Warning( "SHA-256 mismatch for %s", path );
		return false;
	}
	key.Update( digest, sizeof( digest ) );
	return true;
}

bool ReadModel( const char *name, ModelData &model, idCrypto::SHA256Stream &key ) {
	for ( const ModelReference &entry : models ) {
		if ( !idStr::Cmp( name, entry.name ) ) {
			const idStr base = va( "upscale/%s/model", name );
			return ReadMember( base + ".param", entry.paramSize, entry.paramHash, model.param, key ) &&
				   ReadMember( base + ".bin", entry.weightSize, entry.weightHash, model.weights, key );
		}
	}
	return false;
}

bool Load( jkxInference &model, const ModelData &data, int scale, int gpu ) {
	return model.Load( data.param.Ptr( ), data.param.Num( ), data.weights.Ptr( ), data.weights.Num( ), scale, gpu );
}

float Sinc( float x ) {
	const float radians = x * idMath::PI;
	return x == 0 ? 1 : sinf( radians ) / radians;
}

byte Quantize( float value ) {
	return static_cast<byte>( idMath::ClampInt( 0, 255, int( roundf( value ) ) ) );
}

// Filter both axes separately, wrapping across the original texture seams.
// Lanczos3 resizes the images. A Gaussian isolates the low frequencies.
void Filter( const byte *src, int w, int h, byte *dst, int outW, int outH, bool blur = false ) {
	idTempArray<byte> intermediate( outW * h * 4 );
	for ( int axis = 0; axis < 2; axis++ ) {
		const int		   inLength	 = axis ? h : w;
		const int		   outLength = axis ? outH : outW;
		const int		   lines	 = axis ? outW : h;
		const float		   ratio	 = float( inLength ) / outLength;
		const float		   span		 = ratio > 1 ? ratio : 1;
		const int		   radius	 = blur ? 24 : int( ceilf( 3 * span ) );
		const byte		  *in		 = axis ? intermediate.Ptr( ) : src;
		byte			  *out		 = axis ? dst : intermediate.Ptr( );
		idTempArray<float> weights( 2 * radius + 1 );
		idTempArray<int>   offsets( 2 * radius + 1 );
		for ( int i = 0; i < outLength; i++ ) {
			const float center = ( i + 0.5f ) * ratio - 0.5f;
			const int	first  = int( floorf( center ) ) - radius;
			float		sum	   = 0;
			for ( int k = 0; k <= 2 * radius; k++ ) {
				const float d = ( first + k - center ) / span;
				weights[ k ]  = blur ? expf( -d * d / 128.f ) : ( fabsf( d ) < 3 ? Sinc( d ) * Sinc( d / 3 ) : 0 );
				sum += weights[ k ];
				const int sample = ( ( first + k ) % inLength + inLength ) % inLength;
				offsets[ k ]	 = axis ? sample * outW : sample;
			}
			for ( int j = 0; j < lines; j++ ) {
				float pixel[ 4 ] = { };
				for ( int k = 0; k <= 2 * radius; k++ ) {
					const byte *p = in + 4 * ( offsets[ k ] + ( axis ? j : j * w ) );
					for ( int c = 0; c < 4; c++ ) {
						pixel[ c ] += p[ c ] * weights[ k ];
					}
				}
				byte *p = out + 4 * ( axis ? i * outW + j : j * outW + i );
				for ( int c = 0; c < 4; c++ ) {
					p[ c ] = Quantize( pixel[ c ] / sum );
				}
			}
		}
	}
}

bool Color( const ModelData &data, int gpu, const byte *src, int w, int h, byte *dst ) {
	jkxInference	  model;
	idTempArray<byte> enhanced( w * h * 64 );
	memset( enhanced.Ptr( ), 255, enhanced.Size( ) );
	if ( !Load( model, data, 4, gpu ) || !model.Apply( src, w, h, enhanced.Ptr( ) ) ) {
		return false;
	}
	for ( int i = 3; i < w * h * 4; i += 4 ) {
		if ( src[ i ] != 255 ) {
			if ( !model.Apply( src, w, h, enhanced.Ptr( ), true ) ) {
				return false;
			}
			break;
		}
	}

	const int		  width	 = w * 2;
	const int		  height = h * 2;
	const int		  bytes	 = width * height * 4;
	idTempArray<byte> original( bytes );
	idTempArray<byte> low( bytes );
	idTempArray<byte> reference( bytes );
	Filter( enhanced.Ptr( ), w * 4, h * 4, dst, width, height );
	Filter( src, w, h, original.Ptr( ), width, height );
	Filter( dst, width, height, low.Ptr( ), width, height, true );
	Filter( original.Ptr( ), width, height, reference.Ptr( ), width, height, true );
	// Preserve the original palette while adding high-frequency detail.
	for ( int i = 0; i < bytes; i++ ) {
		if ( i % 4 != 3 ) {
			const int corrected = idMath::ClampInt( 0, 255, dst[ i ] - low[ i ] + reference[ i ] );
			dst[ i ]			= Quantize( 0.2f * original[ i ] + 0.8f * corrected );
		}
	}
	return true;
}

bool Material( const ModelData &data, int gpu, const byte *color, int w, int h, byte *dst, bool roughness ) {
	jkxInference model;
	memset( dst, 255, w * h * 4 );
	if ( !Load( model, data, 1, gpu ) || !model.Apply( color, w, h, dst ) ) {
		return false;
	}
	if ( roughness ) {
		for ( int i = 0; i < w * h * 4; i += 4 ) {
			const byte mean = byte( ( dst[ i ] + dst[ i + 1 ] + dst[ i + 2 ] + 1 ) / 3 );
			dst[ i ]		= mean;
			dst[ i + 1 ]	= mean;
			dst[ i + 2 ]	= mean;
		}
	}
	return true;
}

// Read only the active writable profile. A PK4 entry with the same name
// must never satisfy a cache lookup or supply an output checksum.
idFile *OpenCacheFile( const char *path ) {
	return fileSystem->OpenExplicitFileRead( fileSystem->RelativePathToOSPath( path, "fs_savepath" ) );
}

bool OutputDigest( const idStr &base, const char *name, int size, idStr &sums ) {
	idFile *file = OpenCacheFile( base + "/" + name );
	if ( !file ) {
		return false;
	}
	idCrypto::SHA256Stream hash;
	byte				   block[ 16384 ];
	bool				   valid = file->Length( ) == size;
	while ( valid && size > 0 ) {
		const int count = size < int( sizeof( block ) ) ? size : int( sizeof( block ) );
		valid			= file->Read( block, count ) == count;
		if ( valid ) {
			hash.Update( block, count );
		}
		size -= count;
	}
	fileSystem->CloseFile( file );
	if ( !valid ) {
		return false;
	}
	byte digest[ idCrypto::SHA256_DIGEST_BYTES ];
	hash.Final( digest );
	sums += DigestText( digest ) + "  " + name + "\n";
	return true;
}

bool OutputDigests( const idStr &base, int bytes, idStr &sums ) {
	// R_WriteTGA emits an 18-byte header and an uncompressed BGRA8 raster.
	return OutputDigest( base, "color.tga", bytes + 18, sums ) &&
		   OutputDigest( base, "normal.tga", bytes + 18, sums ) &&
		   OutputDigest( base, "roughness.tga", bytes + 18, sums );
}

bool Cached( const idStr &base, int bytes ) {
	idFile *file = OpenCacheFile( base + "/SHA256SUMS" );
	if ( !file ) {
		return false;
	}
	char	   expected[ 256 ];
	const int  length = file->Length( );
	const bool ok	  = length > 0 && length <= int( sizeof( expected ) ) && file->Read( expected, length ) == length;
	fileSystem->CloseFile( file );
	idStr actual;
	return ok && OutputDigests( base, bytes, actual ) && actual.Length( ) == length &&
		   !memcmp( expected, actual.c_str( ), length );
}

bool Process( const byte *src, int w, int h, const char *name, int gpu ) {
	idCrypto::SHA256Stream key;
	const char *identity = va( "v2/%s/%dx%d/%s", name, w, h, gpu < 0 ? "cpu" : jkxInference::GpuName( gpu ) );
	key.Update( identity, strlen( identity ) + 1 );
	key.Update( src, w * h * 4 );
	ModelData up;
	ModelData normal;
	ModelData rough;
	if ( !ReadModel( name, up, key ) || !ReadModel( "normal", normal, key ) || !ReadModel( "roughness", rough, key ) ) {
		return false;
	}
	byte digest[ idCrypto::SHA256_DIGEST_BYTES ];
	key.Final( digest );
	const idStr base	   = idStr( "upscale/" ) + DigestText( digest );
	const idStr colorPath  = base + "/color.tga";
	const idStr normalPath = base + "/normal.tga";
	const idStr roughPath  = base + "/roughness.tga";
	const int	width	   = w * 2;
	const int	height	   = h * 2;
	const int	bytes	   = width * height * 4;
	if ( Cached( base, bytes ) ) {
		common->Printf( "jkxUpscale cache hit %s\n", base.c_str( ) );
		return true;
	}
	idTempArray<byte> color( bytes );
	idTempArray<byte> normals( bytes );
	idTempArray<byte> roughness( bytes );
	if ( !Color( up, gpu, src, w, h, color.Ptr( ) ) ||
		 !Material( normal, gpu, color.Ptr( ), width, height, normals.Ptr( ), false ) ||
		 !Material( rough, gpu, color.Ptr( ), width, height, roughness.Ptr( ), true ) ) {
		common->Warning( "Model inference failed" );
		return false;
	}
	if ( !R_WriteTGA( colorPath, color.Ptr( ), width, height, false, "fs_savepath" ) ||
		 !R_WriteTGA( normalPath, normals.Ptr( ), width, height, false, "fs_savepath" ) ||
		 !R_WriteTGA( roughPath, roughness.Ptr( ), width, height, false, "fs_savepath" ) ) {
		common->Warning( "Failed to write %s", base.c_str( ) );
		return false;
	}
	// Publish the checksums last so interrupted output never counts as complete.
	idStr sums;
	if ( !OutputDigests( base, bytes, sums ) ||
		 fileSystem->WriteFile( base + "/SHA256SUMS", sums.c_str( ), sums.Length( ), "fs_savepath" ) !=
			 sums.Length( ) ) {
		common->Warning( "Failed to verify output files in %s", base.c_str( ) );
		return false;
	}
	common->Printf( "jkxUpscale wrote %dx%d color, normal and roughness maps to %s\n", width, height, base.c_str( ) );
	return true;
}
}

bool Recommend( idStr &model, int &workers ) {
	idStr selected = model;
	selected.ToLower( );
	// The current pipeline has one tile in flight. Keep originals available
	// when either the adapter, the probe or the memory budget is unavailable.
	workers = 1;
	model	= "original";
	if ( selected == "original" ) {
		return true;
	}
	const bool automatic = selected == "auto";
	if ( !automatic && selected != "span" && selected != "v3" && selected != "v4" ) {
		return false;
	}
	sysMemoryStats_t memory = { };
	Sys_GetCurrentMemoryStatus( memory );
	const int gpu		= jkxInference::DefaultGpu( );
	const int available = jkxInference::AvailableGpuMiB( gpu );
	// Reserve headroom for the engine and desktop. These are conservative
	// per-worker budgets for a full bake, including padded FP32 activations.
	const int ram	   = memory.availPhysical - 1024;
	const int vram	   = available - 512;
	const int probeMiB = selected == "v4" ? 2048 : ( selected == "v3" ? 1024 : 512 );
	if ( ram < probeMiB || vram < probeMiB ) {
		common->Warning( "jkxUpscale lacks a sufficient memory budget (RAM %d MiB, Vulkan %d MiB available)",
						 memory.availPhysical, available );
		return false;
	}

	// Always time just one synchronous inference. Exclude PK4 reads, digest
	// verification and pipeline setup. Never read or populate the image cache.
	ModelData			   data;
	idCrypto::SHA256Stream key;
	jkxInference		   probe;
	const char			  *probeName = automatic ? "span" : selected.c_str( );
	if ( !ReadModel( probeName, data, key ) || !Load( probe, data, 4, gpu ) ) {
		common->Warning( "jkxUpscale cannot load %s for the Vulkan benchmark", probeName );
		return false;
	}
	constexpr int	  side = 128;
	idTempArray<byte> input( side * side * 4 );
	idTempArray<byte> output( side * side * 64 );
	for ( int i = 0; i < side * side; i++ ) {
		input[ i * 4 ]	   = byte( ( i % side ) * 2 );
		input[ i * 4 + 1 ] = byte( ( i / side ) * 2 );
		input[ i * 4 + 2 ] = byte( ( i ^ ( i / side ) ) & 255 );
		input[ i * 4 + 3 ] = 255;
	}
	const unsigned start = Sys_Milliseconds( );
	if ( !probe.Apply( input.Ptr( ), side, side, output.Ptr( ) ) ) {
		common->Warning( "jkxUpscale Vulkan benchmark failed" );
		return false;
	}
	const unsigned ms		= unsigned( Sys_Milliseconds( ) ) - start;
	const int	   capacity = ram < vram ? ram : vram;
	// Keep slower devices on SPAN. The larger graphs need more memory
	// and substantially more computation per tile than the timing probe.
	if ( automatic ) {
		if ( ms <= 15 && capacity >= 4096 ) {
			selected = "v4";
		} else if ( ms <= 50 && capacity >= 2048 ) {
			selected = "v3";
		} else {
			selected = "span";
		}
	}
	common->Printf( "jkxUpscale %s on %s took %u ms per tile, RAM %d MiB and Vulkan %d MiB available. Recommended %s "
					"with %d worker\n",
					probeName, jkxInference::GpuName( gpu ), ms, memory.availPhysical, available, selected.c_str( ),
					workers );
	model = selected;
	return true;
}

void Command( const idCmdArgs &args ) {
	if ( args.Argc( ) == 2 && !idStr::Icmp( args.Argv( 1 ), "auto" ) ) {
		idStr model	  = "auto";
		int	  workers = 1;
		if ( !Recommend( model, workers ) ) {
			common->Printf( "jkxUpscale recommends original textures\n" );
		}
		return;
	}
	const bool cpu	 = args.Argc( ) >= 3 && !idStr::Icmp( args.Argv( args.Argc( ) - 1 ), "cpu" );
	const int  count = args.Argc( ) - ( cpu ? 1 : 0 );
	idStr	   name	 = count == 3 ? args.Argv( 2 ) : "span";
	name.ToLower( );
	if ( count < 2 || count > 3 || ( name != "span" && name != "v3" && name != "v4" ) ) {
		common->Printf( "Usage jkxUpscale auto or jkxUpscale imageName [span|v3|v4] [cpu]\n" );
		return;
	}
	const int gpu = cpu ? -1 : jkxInference::DefaultGpu( );
	if ( !cpu && !jkxInference::GpuName( gpu ) ) {
		common->Warning( "No Vulkan adapter available. Append cpu to select CPU inference." );
		return;
	}
	byte *src	 = nullptr;
	int	  width	 = 0;
	int	  height = 0;
	R_LoadImage( args.Argv( 1 ), &src, &width, &height, nullptr, false );
	if ( !src ) {
		common->Warning( "Could not load %s", args.Argv( 1 ) );
		return;
	}
	if ( width < 1 || height < 1 || width > 1024 || height > 1024 ) {
		common->Warning( "jkxUpscale requires input dimensions from 1 to 1024" );
	} else {
		common->Printf( "jkxUpscale %s on %s\n", name.c_str( ), cpu ? "CPU" : jkxInference::GpuName( gpu ) );
		if ( !Process( src, width, height, name, gpu ) ) {
			common->Warning( "jkxUpscale failed for %s", args.Argv( 1 ) );
		}
	}
	R_StaticFree( src );
}
}
#endif
