// Copyright (C) 2026 JKX
#include "Upscale.h"

#if defined( JKX_NCNN )
#include "../../idlib/CryptoHash.h"
#include "../../imagetools/ImageTools.h"
#include "Inference.h"
#include <SDL3/SDL_thread.h>
#include <SDL3/SDL_mutex.h>
#include <SDL3/SDL_atomic.h>
#include <SDL3/SDL_timer.h>

namespace jkxUpscale {
namespace {
struct ModelView {
	const byte *param;
	int			paramSize;
	const byte *weights;
	int			weightSize;
};

struct ModelData {
	idList<byte> param;
	idList<byte> weights;

	ModelView View( ) const {
		return { param.Ptr( ), param.Num( ), weights.Ptr( ), weights.Num( ) };
	}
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
	{ "span", 3025, "10722befc934c4eca84a3b60aedc80cea7d3c52453cbd9dfac396447477b2e66", 1705240,
	  "757603be35c0e357517acfff133fabc14ef44319895a23828e01ec83f91cfad3" },
	{ "normal", 3023, "aba2284232ffc4da7b2f234137d6d3f591ff5f3da2cb083bbd4d1e6dbeecd832", 1627300,
	  "59bf59044920f640f02656afbabda4e8332c01cdd3039faaec9a148e71b1e619" },
	{ "roughness", 3023, "aba2284232ffc4da7b2f234137d6d3f591ff5f3da2cb083bbd4d1e6dbeecd832", 1627300,
	  "71cc5b47b4e3b4644136d9e38b47475cf6fa9d5d86ff256227d71c1ac69d1c7b" },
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

bool ReadMember( const char *path, int size, const char *expected, idList<byte> &bytes ) {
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

	return true;
}

bool ReadModel( const char *name, ModelData &model ) {
	for ( const ModelReference &entry : models ) {
		if ( !idStr::Cmp( name, entry.name ) ) {
			const idStr base = va( "upscale/%s/model", name );
			return ReadMember( base + ".param", entry.paramSize, entry.paramHash, model.param ) &&
				   ReadMember( base + ".bin", entry.weightSize, entry.weightHash, model.weights );
		}
	}
	return false;
}

bool Load( jkxInference &model, const ModelView &data, int scale, int gpu ) {
	return model.Load( data.param, data.paramSize, data.weights, data.weightSize, scale, gpu );
}

// This worker view only borrows buffers prepared on the main thread. No
// engine allocators, filesystem calls or console callbacks run on the worker.
struct Work {
	ModelView	   models[ 3 ];
	const byte	  *src;
	byte		  *color;
	byte		  *normal;
	byte		  *roughness;
	byte		  *scratch;
	int			   w;
	int			   h;
	int			   gpu;
	SDL_Semaphore *permit	 = nullptr;
	SDL_AtomicInt  cancelled = { };
	SDL_AtomicInt  done		 = { };
};

bool Stopped( Work &work ) {
	return SDL_GetAtomicInt( &work.cancelled ) != 0;
}

bool WaitForTile( void *context ) {
	Work &work = *static_cast<Work *>( context );
	if ( work.permit ) {
		SDL_WaitSemaphore( work.permit );
	}
	return !Stopped( work );
}

float Sinc( float x ) {
	const float radians = x * 3.14159265f;
	return x == 0 ? 1 : sinf( radians ) / radians;
}

byte Quantize( float value ) {
	return value <= 0 ? 0 : ( value >= 255 ? 255 : static_cast<byte>( roundf( value ) ) );
}

// Filter both axes separately, wrapping across the original texture seams.
// Lanczos3 resizes the images. A Gaussian isolates the low frequencies.
bool Filter( Work &work, const byte *src, int w, int h, byte *dst, int outW, int outH, bool blur = false ) {
	// Input sizes are 1x, 2x or 4x and the destination is always 2x.
	byte *intermediate = work.scratch + 64 * work.w * work.h;
	for ( int axis = 0; axis < 2; axis++ ) {
		const int	inLength  = axis ? h : w;
		const int	outLength = axis ? outH : outW;
		const int	lines	  = axis ? outW : h;
		const float ratio	  = float( inLength ) / outLength;
		const float span	  = ratio > 1 ? ratio : 1;
		const int	radius	  = blur ? 24 : int( ceilf( 3 * span ) );
		const byte *in		  = axis ? intermediate : src;
		byte	   *out		  = axis ? dst : intermediate;
		float		weights[ 49 ];
		int			offsets[ 49 ];
		for ( int i = 0; i < outLength; i++ ) {
			if ( Stopped( work ) ) {
				return false;
			}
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
	return true;
}

bool Color( Work &work ) {
	const int	 w	 = work.w;
	const int	 h	 = work.h;
	const byte	*src = work.src;
	byte		*dst = work.color;
	jkxInference model;
	byte		*enhanced = work.scratch;
	memset( enhanced, 255, w * h * 64 );
	if ( Stopped( work ) || !Load( model, work.models[ 0 ], 4, work.gpu ) ||
		 !model.Apply( src, w, h, enhanced, false, WaitForTile, &work ) ) {
		return false;
	}
	for ( int i = 3; i < w * h * 4; i += 4 ) {
		if ( src[ i ] != 255 ) {
			if ( !model.Apply( src, w, h, enhanced, true, WaitForTile, &work ) ) {
				return false;
			}
			break;
		}
	}
	const int width	 = w * 2;
	const int height = h * 2;
	const int bytes	 = width * height * 4;
	if ( !Filter( work, enhanced, w * 4, h * 4, dst, width, height ) ) {
		return false;
	}
	// The full 4x raster is dead after downsampling. Reuse it for three 2x images.
	byte *original	= enhanced;
	byte *low		= original + bytes;
	byte *reference = low + bytes;
	if ( !Filter( work, src, w, h, original, width, height ) ||
		 !Filter( work, dst, width, height, low, width, height, true ) ||
		 !Filter( work, original, width, height, reference, width, height, true ) ) {
		return false;
	}
	// Preserve the original palette while adding high-frequency detail.
	for ( int i = 0; i < bytes; i++ ) {
		if ( i % 4 != 3 ) {
			const int corrected = Quantize( float( dst[ i ] - low[ i ] + reference[ i ] ) );
			dst[ i ]			= Quantize( 0.2f * original[ i ] + 0.8f * corrected );
		}
	}
	return true;
}

bool Material( Work &work, bool roughness ) {
	const int	 w	 = work.w * 2;
	const int	 h	 = work.h * 2;
	byte		*dst = roughness ? work.roughness : work.normal;
	jkxInference model;
	memset( dst, 255, w * h * 4 );
	if ( Stopped( work ) || !Load( model, work.models[ roughness ? 2 : 1 ], 1, work.gpu ) ||
		 !model.Apply( work.color, w, h, dst, false, WaitForTile, &work ) ) {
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

// Interactive development launches share generated maps across profiles.
// The filesystem uses fs_savepath when this startup-only root is empty.
idCVar upscalePath( "jkx_upscalePath", "", CVAR_SYSTEM | CVAR_INIT, "root for generated PBR textures" );

// Read only the selected writable directory. A PK4 entry with the same name
// must never satisfy a cache lookup or supply an output checksum.
idFile *OpenCacheFile( const char *path ) {
	return fileSystem->OpenExplicitFileRead( fileSystem->RelativePathToOSPath( path, upscalePath.GetName( ) ) );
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

// All ownership stays on the main thread through SDL_WaitThread. Only
// Work, its borrowed buffers, and the SDL synchronization objects are shared.
struct Job {
	idStr		 base;
	ModelData	 data[ 3 ];
	idList<byte> pixels;
	Work		 work	= { };
	byte		*source = nullptr;
	SDL_Thread	*thread = nullptr;
	bool		 cached = false;

	~Job( ) {
		if ( work.permit ) {
			SDL_DestroySemaphore( work.permit );
		}
		if ( source ) {
			R_StaticFree( source );
		}
	}
};

Job *active = nullptr;

idStr CachePath( const Work &work, const idStr &name, bool cpu ) {
	// Bind output to the decoded image, filter revision and pinned graph
	// identities. A compatible cached bake is independent of the adapter.
	idCrypto::SHA256Stream key;
	const char			  *identity = va( "v3/%s/%dx%d/%s", name.c_str( ), work.w, work.h, cpu ? "cpu" : "vulkan" );
	key.Update( identity, strlen( identity ) + 1 );
	key.Update( work.src, work.w * work.h * 4 );
	const char *names[] = { name.c_str( ), "normal", "roughness" };
	for ( const char *required : names ) {
		for ( const ModelReference &entry : models ) {
			if ( !idStr::Cmp( required, entry.name ) ) {
				key.Update( entry.paramHash, 64 );
				key.Update( entry.weightHash, 64 );
				break;
			}
		}
	}
	byte digest[ idCrypto::SHA256_DIGEST_BYTES ];
	key.Final( digest );
	return idStr( "upscale/" ) + DigestText( digest );
}

bool FindCached( Job &job, const idStr &name, bool cpu ) {
	const int bytes = job.work.w * job.work.h * 16;
	job.base		= CachePath( job.work, name, cpu );
	if ( Cached( job.base, bytes ) ) {
		return true;
	}
	if ( !cpu ) {
		const idStr alternate = CachePath( job.work, name, true );
		if ( Cached( alternate, bytes ) ) {
			job.base = alternate;
			return true;
		}
	}
	return false;
}

bool Prepare( Job &job, const char *image, const char *model, bool cpu, bool cacheOnly, bool verbose ) {
	if ( !image || !*image || !model ) {
		return false;
	}
	idStr name = model;
	name.ToLower( );
	const bool automatic = cacheOnly && name == "auto";
	if ( !automatic && name != "span" && name != "v3" && name != "v4" ) {
		return false;
	}
	Work &work = job.work;
	R_LoadImage( image, &job.source, &work.w, &work.h, nullptr, false );
	if ( !job.source || work.w < 1 || work.h < 1 || work.w > 1024 || work.h > 1024 ) {
		common->Warning( "jkxUpscale requires a readable image with dimensions from 1 to 1024" );
		return false;
	}
	work.src		= job.source;
	const int bytes = work.w * work.h * 16;
	// Decode once for all automatic choices, preserving model and CPU cache precedence.
	if ( automatic ) {
		job.cached = FindCached( job, "v4", cpu ) || FindCached( job, "v3", cpu ) || FindCached( job, "span", cpu );
	} else {
		job.cached = FindCached( job, name, cpu );
	}
	if ( job.cached ) {
		if ( verbose ) {
			common->Printf( "jkxUpscale cache hit %s\n", job.base.c_str( ) );
		}
		return true;
	}
	if ( cacheOnly ) {
		return false;
	}
	const char *names[] = { name.c_str( ), "normal", "roughness" };
	work.gpu			= cpu ? -1 : jkxInference::DefaultGpu( );
	if ( !cpu && !jkxInference::GpuName( work.gpu ) ) {
		common->Warning( "No Vulkan adapter available for jkxUpscale" );
		return false;
	}
	for ( int i = 0; i < 3; i++ ) {
		if ( !ReadModel( names[ i ], job.data[ i ] ) ) {
			return false;
		}
		work.models[ i ] = job.data[ i ].View( );
	}
	// Three 2x outputs, a 4x enhanced image and a 2x-by-4x filter buffer.
	job.pixels.SetNum( bytes * 9 );
	work.color	   = job.pixels.Ptr( );
	work.normal	   = work.color + bytes;
	work.roughness = work.normal + bytes;
	work.scratch   = work.roughness + bytes;
	if ( verbose ) {
		common->Printf( "jkxUpscale %s on %s\n", name.c_str( ), cpu ? "CPU" : jkxInference::GpuName( work.gpu ) );
	}
	return true;
}

bool Infer( Work &work ) {
	return Color( work ) && Material( work, false ) && Material( work, true );
}

int SDLCALL Run( void *context ) {
	Work	  &work	   = *static_cast<Work *>( context );
	const bool success = Infer( work );
	SDL_SetAtomicInt( &work.done, 1 );
	return success ? 1 : -1;
}

bool Publish( const Job &job, bool verbose ) {
	const idStr &base		= job.base;
	const Work	&work		= job.work;
	const int	 width		= work.w * 2;
	const int	 height		= work.h * 2;
	const int	 bytes		= width * height * 4;
	const idStr	 colorPath	= base + "/color.tga";
	const idStr	 normalPath = base + "/normal.tga";
	const idStr	 roughPath	= base + "/roughness.tga";
	const char	*root		= upscalePath.GetName( );
	if ( !R_WriteTGA( colorPath, work.color, width, height, false, root ) ||
		 !R_WriteTGA( normalPath, work.normal, width, height, false, root ) ||
		 !R_WriteTGA( roughPath, work.roughness, width, height, false, root ) ) {
		common->Warning( "Failed to write %s", base.c_str( ) );
		return false;
	}
	// Publish the checksums last so interrupted output never counts as complete.
	idStr sums;
	if ( !OutputDigests( base, bytes, sums ) ||
		 fileSystem->WriteFile( base + "/SHA256SUMS", sums.c_str( ), sums.Length( ), root ) != sums.Length( ) ) {
		common->Warning( "Failed to verify output files in %s", base.c_str( ) );
		return false;
	}
	if ( verbose ) {
		common->Printf( "jkxUpscale wrote %dx%d color, normal and roughness maps to %s\n", width, height,
						base.c_str( ) );
	}
	return true;
}
}

bool Begin( const char *image, const char *model, bool &cached ) {
	if ( active ) {
		return false;
	}
	Job *job = new Job;
	if ( !Prepare( *job, image, model, false, false, cvarSystem->GetCVarBool( "jkx_traceEnhancement" ) ) ) {
		delete job;
		return false;
	}
	if ( !job->cached ) {
		job->work.permit = SDL_CreateSemaphore( 0 );
		if ( job->work.permit ) {
			job->thread = SDL_CreateThread( Run, "jkxUpscale", &job->work );
		}
		if ( !job->thread ) {
			delete job;
			return false;
		}
	}
	cached = job->cached;
	active = job;
	return true;
}

bool Lookup( const char *image, const char *model, idStr &base ) {
	Job job;
	if ( !Prepare( job, image, model, false, true, cvarSystem->GetCVarBool( "jkx_traceEnhancement" ) ) ) {
		return false;
	}
	base = job.base;
	return true;
}

void AllowTile( ) {
	if ( active && active->thread && SDL_GetSemaphoreValue( active->work.permit ) == 0 ) {
		SDL_SignalSemaphore( active->work.permit );
	}
}

int Poll( idStr &base ) {
	if ( !active ) {
		return -1;
	}
	bool success = active->cached;
	if ( active->thread ) {
		if ( !SDL_GetAtomicInt( &active->work.done ) ) {
			return 0;
		}
		int status = -1;
		SDL_WaitThread( active->thread, &status );
		active->thread = nullptr;
		success		   = status == 1 && Publish( *active, cvarSystem->GetCVarBool( "jkx_traceEnhancement" ) );
	}
	if ( success ) {
		base = active->base;
	}
	delete active;
	active = nullptr;
	return success ? 1 : -1;
}

void Cancel( ) {
	if ( active && active->thread ) {
		SDL_SetAtomicInt( &active->work.cancelled, 1 );
		SDL_SignalSemaphore( active->work.permit );
		SDL_WaitThread( active->thread, nullptr );
	}
	delete active;
	active = nullptr;
}

bool Recommend( idStr &model, int &workers, bool verbose ) {
	idStr selected = model;
	selected.ToLower( );
	// The current pipeline has one tile in flight. Keep originals available
	// when either the adapter, the probe or the memory budget is unavailable.
	workers = 1;
	model	= "original";
	if ( selected == "original" ) {
		return true;
	}
	if ( active ) {
		return false;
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
	ModelData	 data;
	jkxInference probe;
	const char	*probeName = automatic ? "span" : selected.c_str( );
	if ( !ReadModel( probeName, data ) || !Load( probe, data.View( ), 4, gpu ) ) {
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
	if ( verbose ) {
		common->Printf(
			"jkxUpscale %s on %s took %u ms per tile, RAM %d MiB and Vulkan %d MiB available. Recommended %s "
			"with %d worker\n",
			probeName, jkxInference::GpuName( gpu ), ms, memory.availPhysical, available, selected.c_str( ), workers );
	}
	model = selected;
	return true;
}

#include "Shared.inl"

void Command( const idCmdArgs &args ) {
	if ( active ) {
		common->Warning( "jkxUpscale is busy" );
		return;
	}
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
	Job job;
	if ( !Prepare( job, args.Argv( 1 ), name.c_str( ), cpu, false, true ) ||
		 ( !job.cached && ( !Infer( job.work ) || !Publish( job, true ) ) ) ) {
		common->Warning( "jkxUpscale failed for %s", args.Argv( 1 ) );
	}
}
}
#endif
