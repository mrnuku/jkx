// Copyright (C) 2026 JKX
#include "src/imagetools/ImageTools.h"
#include "src/idlib/containers/List.h"
#include <stdarg.h>
extern "C" {
#include "src/external/jpeg-6/jpeglib.h"
}

int ImageTgaFixtures( );

static int failures = 0;

static void Check( bool condition, const char *message ) {
	if ( !condition ) {
		fprintf( stderr, "ImageDecodeTest: %s\n", message );
		++failures;
	}
}

void *R_ClearedStaticAlloc( size_t bytes ) {
	void *memory = calloc( 1, bytes );
	assert( memory != NULL );
	return memory;
}

void R_StaticFree( void *memory ) {
	free( memory );
}

extern "C" void jpg_Error( const char *format, ... ) {
	va_list args;
	va_start( args, format );
	vfprintf( stderr, format, args );
	va_end( args );
	abort( );
}

extern "C" void jpg_Printf( const char *format, ... ) {
	( void )format;
}

struct fixtureDestination_t {
	jpeg_destination_mgr base;
	byte				 buffer[ 4096 ];
	idList<byte>		*bytes;
};

static void DestinationStart( j_compress_ptr codec ) {
	fixtureDestination_t *destination  = reinterpret_cast<fixtureDestination_t *>( codec->dest );
	destination->base.next_output_byte = destination->buffer;
	destination->base.free_in_buffer   = sizeof( destination->buffer );
}

static void DestinationAppend( fixtureDestination_t *destination, int count ) {
	const int offset = destination->bytes->Num( );
	assert( offset + count < 65536 );
	destination->bytes->SetNum( offset + count );
	memcpy( destination->bytes->Ptr( ) + offset, destination->buffer, size_t( count ) );
}

static boolean DestinationFull( j_compress_ptr codec ) {
	fixtureDestination_t *destination = reinterpret_cast<fixtureDestination_t *>( codec->dest );
	DestinationAppend( destination, sizeof( destination->buffer ) );
	DestinationStart( codec );
	return TRUE;
}

static void DestinationFinish( j_compress_ptr codec ) {
	fixtureDestination_t *destination = reinterpret_cast<fixtureDestination_t *>( codec->dest );
	DestinationAppend( destination, int( sizeof( destination->buffer ) - destination->base.free_in_buffer ) );
}

static idList<byte> JpegFixture( bool grayscale, bool progressive ) {
	idList<byte>		 bytes;
	jpeg_compress_struct codec = { };
	jpeg_error_mgr		 error;
	codec.err = jpeg_std_error( &error );
	jpeg_create_compress( &codec );
	fixtureDestination_t destination	 = { };
	destination.bytes					 = &bytes;
	destination.base.init_destination	 = DestinationStart;
	destination.base.empty_output_buffer = DestinationFull;
	destination.base.term_destination	 = DestinationFinish;
	codec.dest							 = &destination.base;
	codec.image_width					 = 7;
	codec.image_height					 = 5;
	codec.input_components				 = grayscale ? 1 : 4;
	codec.in_color_space				 = grayscale ? JCS_GRAYSCALE : JCS_RGB;
	jpeg_set_defaults( &codec );
	jpeg_set_quality( &codec, 100, TRUE );
	for ( int i = 0; i < codec.num_components; ++i ) {
		codec.comp_info[ i ].h_samp_factor = 1;
		codec.comp_info[ i ].v_samp_factor = 1;
	}
	if ( progressive ) {
		jpeg_simple_progression( &codec );
	}
	jpeg_start_compress( &codec, TRUE );
	byte row[ 28 ];
	while ( codec.next_scanline < codec.image_height ) {
		for ( int x = 0; x < 7; ++x ) {
			if ( grayscale ) {
				row[ x ] = byte( x * 20 + codec.next_scanline * 10 );
			} else {
				row[ x * 4 ]	 = byte( x * 20 );
				row[ x * 4 + 1 ] = byte( codec.next_scanline * 30 );
				row[ x * 4 + 2 ] = byte( ( x + codec.next_scanline ) * 12 );
				row[ x * 4 + 3 ] = 13;
			}
		}
		JSAMPROW pointer = row;
		jpeg_write_scanlines( &codec, &pointer, 1 );
	}
	jpeg_finish_compress( &codec );
	jpeg_destroy_compress( &codec );
	return bytes;
}

static bool CancelDecode( void *opaque ) {
	int *remaining = static_cast<int *>( opaque );
	return --*remaining <= 0;
}

static int InspectJpeg( const char *path ) {
	FILE *file = fopen( path, "rb" );
	if ( file == NULL || fseek( file, 0, SEEK_END ) != 0 ) {
		if ( file != NULL ) {
			fclose( file );
		}
		return 2;
	}
	const long length = ftell( file );
	if ( length < 0 || length > 64 * 1024 * 1024 || fseek( file, 0, SEEK_SET ) != 0 ) {
		fclose( file );
		return 2;
	}
	idList<byte> encoded;
	encoded.SetNum( int( length ) );
	const bool read = fread( encoded.Ptr( ), 1, size_t( length ), file ) == size_t( length );
	fclose( file );
	if ( !read ) {
		return 2;
	}
	idList<byte>			pixels;
	int						width;
	int						height;
	imageDecodeDiagnostic_t diagnostic;
	const bool				decoded = R_DecodeJpegMemory( encoded.Ptr( ), encoded.Num( ), pixels, width, height,
														  imageDecodeSettings_t( ), diagnostic );
	printf(
		"{\"ok\":%s,\"width\":%d,\"height\":%d,\"bytes\":%d,\"error\":%d,\"peakWorkingBytes\":%llu,\"work\":%llu}\n",
		decoded ? "true" : "false", width, height, pixels.Num( ), int( diagnostic.error ),
		static_cast<unsigned long long>( diagnostic.peakWorkingBytes ),
		static_cast<unsigned long long>( diagnostic.work ) );
	return decoded ? 0 : 1;
}

int main( int argc, char **argv ) {
	if ( argc == 3 && strcmp( argv[ 1 ], "--write-fixture" ) == 0 ) {
		const idList<byte> encoded = JpegFixture( false, true );
		FILE			  *file	   = fopen( argv[ 2 ], "wb" );
		if ( file == NULL ) {
			return 2;
		}
		const bool written = fwrite( encoded.Ptr( ), 1, size_t( encoded.Num( ) ), file ) == size_t( encoded.Num( ) );
		const int  closed  = fclose( file );
		return written && closed == 0 ? 0 : 2;
	}
	if ( argc == 2 ) {
		return InspectJpeg( argv[ 1 ] );
	}
	for ( int kind = 0; kind < 4; ++kind ) {
		const bool				grayscale = ( kind & 1 ) != 0;
		const idList<byte>		encoded	  = JpegFixture( grayscale, ( kind & 2 ) != 0 );
		const idList<byte>		original  = encoded;
		idList<byte>			pixels;
		int						width;
		int						height;
		imageDecodeSettings_t	settings;
		imageDecodeDiagnostic_t diagnostic;
		const bool				baseline =
			R_DecodeJpegMemory( encoded.Ptr( ), encoded.Num( ), pixels, width, height, settings, diagnostic );
		if ( !baseline ) {
			fprintf( stderr, "JPEG fixture kind %d failed: error %d, codec message %d\n", kind, int( diagnostic.error ),
					 diagnostic.codecMessage );
		}
		Check( baseline && width == 7 && height == 5 && pixels.Num( ) == 140 && diagnostic.error == IMAGE_DECODE_OK,
			   "baseline/progressive color/grayscale decode failed" );
		if ( pixels.Num( ) != 140 ) {
			continue;
		}
		for ( int y = 0; y < 5; ++y ) {
			for ( int x = 0; x < 7; ++x ) {
				const byte *pixel		= pixels.Ptr( ) + ( y * 7 + x ) * 4;
				const int expected[ 3 ] = { grayscale ? x * 20 + y * 10 : x * 20, grayscale ? x * 20 + y * 10 : y * 30,
											grayscale ? x * 20 + y * 10 : ( x + y ) * 12 };
				for ( int channel = 0; channel < 3; ++channel ) {
					Check( abs( int( pixel[ channel ] ) - expected[ channel ] ) <= 3,
						   "RGBA color/order differs from fixture" );
				}
				Check( pixel[ 3 ] == 255, "JPEG alpha was not initialized" );
			}
		}
		const uint64_t fullWork = diagnostic.work;
		const size_t   peak		= diagnostic.peakWorkingBytes;
		for ( size_t budget = 65536; budget < peak; budget += 1024 ) {
			settings.memoryLimit = budget;
			const bool result =
				R_DecodeJpegMemory( encoded.Ptr( ), encoded.Num( ), pixels, width, height, settings, diagnostic );
			Check( diagnostic.peakWorkingBytes <= budget &&
					   ( result || ( diagnostic.error == IMAGE_DECODE_MEMORY_LIMIT && pixels.Num( ) == 0 &&
									 width == 0 && height == 0 ) ),
				   "JPEG pool/output allocation escaped its working budget" );
		}
		settings			 = imageDecodeSettings_t( );
		settings.maximumWork = fullWork - 1;
		Check( !R_DecodeJpegMemory( encoded.Ptr( ), encoded.Num( ), pixels, width, height, settings, diagnostic ) &&
				   diagnostic.error == IMAGE_DECODE_WORK_LIMIT && pixels.Num( ) == 0,
			   "work limit left a partial image" );
		settings		   = imageDecodeSettings_t( );
		int remaining	   = 3;
		settings.cancelled = CancelDecode;
		settings.context   = &remaining;
		Check( !R_DecodeJpegMemory( encoded.Ptr( ), encoded.Num( ), pixels, width, height, settings, diagnostic ) &&
				   diagnostic.error == IMAGE_DECODE_CANCELLED && pixels.Num( ) == 0,
			   "decode cancellation ignored" );
		settings			   = imageDecodeSettings_t( );
		settings.maximumPixels = 1;
		Check( !R_DecodeJpegMemory( encoded.Ptr( ), encoded.Num( ), pixels, width, height, settings, diagnostic ) &&
				   diagnostic.error == IMAGE_DECODE_MEMORY_LIMIT && width == 0 && height == 0,
			   "pixel limit ignored" );
		settings = imageDecodeSettings_t( );
		for ( int length = 0; length < encoded.Num( ); ++length ) {
			Check(
				!R_DecodeJpegMemory( encoded.Ptr( ), size_t( length ), pixels, width, height, settings, diagnostic ) &&
					pixels.Num( ) == 0 && width == 0 && height == 0,
				"truncated JPEG accepted or retained partial pixels" );
		}
		idList<byte> alias = encoded;
		Check( !R_DecodeJpegMemory( alias.Ptr( ), alias.Num( ), alias, width, height, settings, diagnostic ) &&
				   diagnostic.error == IMAGE_DECODE_BAD_INPUT && alias.Num( ) == encoded.Num( ) &&
				   memcmp( alias.Ptr( ), encoded.Ptr( ), alias.Num( ) ) == 0,
			   "aliased input was freed or changed" );
		Check( original.Num( ) == encoded.Num( ) && memcmp( original.Ptr( ), encoded.Ptr( ), encoded.Num( ) ) == 0,
			   "decoder modified input bytes" );
	}
	failures += ImageTgaFixtures( );
	if ( failures == 0 ) {
		printf( "Bounded native image decode fixtures passed\n" );
	}
	return failures == 0 ? 0 : 1;
}
