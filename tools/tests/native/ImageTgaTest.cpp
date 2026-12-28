// Copyright (C) 2026 JKX
#include "src/imagetools/ImageTools.h"
#include "src/idlib/containers/List.h"

static int failures = 0;

static void Check( bool condition, const char *message ) {
	if ( !condition ) {
		fprintf( stderr, "ImageTgaTest: %s\n", message );
		++failures;
	}
}

static bool CancelTga( void *opaque ) {
	int *remaining = static_cast<int *>( opaque );
	return --*remaining == 0;
}

int ImageTgaFixtures( ) {
	const byte expected[ 16 ] = { 10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110, 120, 130, 140, 150, 160 };
	for ( int variant = 0; variant < 16; ++variant ) {
		const bool	 grayscale = ( variant & 1 ) != 0;
		const bool	 rle	   = ( variant & 2 ) != 0;
		const int	 origin	   = ( variant & 12 ) << 2;
		idList<byte> encoded;
		const int	 pixelBytes = grayscale ? 1 : 4;
		encoded.SetNum( 21 + ( rle ? 1 : 0 ) + pixelBytes * 4 );
		memset( encoded.Ptr( ), 0, size_t( encoded.Num( ) ) );
		encoded[ 0 ]  = 3;
		encoded[ 2 ]  = byte( ( grayscale ? 3 : 2 ) + ( rle ? 8 : 0 ) );
		encoded[ 12 ] = 2;
		encoded[ 14 ] = 2;
		encoded[ 16 ] = byte( pixelBytes * 8 );
		encoded[ 17 ] = byte( origin | ( grayscale ? 0 : 8 ) );
		memcpy( encoded.Ptr( ) + 18, "id!", 3 );
		int at = 21;
		if ( rle ) {
			encoded[ at++ ] = 3;
		}
		for ( int i = 0; i < 4; ++i ) {
			const int row		  = ( origin & 32 ) != 0 ? i / 2 : 1 - i / 2;
			const int column	  = ( origin & 16 ) != 0 ? 1 - i % 2 : i % 2;
			const int destination = row * 2 + column;
			if ( grayscale ) {
				encoded[ at++ ] = expected[ destination * 4 ];
			} else {
				encoded[ at++ ] = expected[ destination * 4 + 2 ];
				encoded[ at++ ] = expected[ destination * 4 + 1 ];
				encoded[ at++ ] = expected[ destination * 4 ];
				encoded[ at++ ] = expected[ destination * 4 + 3 ];
			}
		}
		const idList<byte>		original = encoded;
		idList<byte>			rgba;
		int						width;
		int						height;
		imageDecodeSettings_t	settings;
		imageDecodeDiagnostic_t diagnostic;
		Check( R_DecodeTgaMemory( encoded.Ptr( ), encoded.Num( ), rgba, width, height, settings, diagnostic ) &&
				   width == 2 && height == 2 && rgba.Num( ) == 16,
			   "raw/RLE TGA or origin normalization failed" );
		if ( rgba.Num( ) == 16 ) {
			for ( int i = 0; i < 16; ++i ) {
				const int target = grayscale ? ( i % 4 == 3 ? 255 : expected[ i - i % 4 ] ) : expected[ i ];
				Check( rgba[ i ] == target, "TGA channels/alpha/orientation differ" );
			}
		}
		settings.memoryLimit = diagnostic.peakWorkingBytes - 1;
		Check( !R_DecodeTgaMemory( encoded.Ptr( ), encoded.Num( ), rgba, width, height, settings, diagnostic ) &&
				   diagnostic.error == IMAGE_DECODE_MEMORY_LIMIT && rgba.Num( ) == 0,
			   "TGA memory limit ignored" );
		settings			 = imageDecodeSettings_t( );
		settings.maximumWork = uint64_t( encoded.Num( ) ) + 3;
		Check( !R_DecodeTgaMemory( encoded.Ptr( ), encoded.Num( ), rgba, width, height, settings, diagnostic ) &&
				   diagnostic.error == IMAGE_DECODE_WORK_LIMIT && rgba.Num( ) == 0,
			   "TGA work limit ignored" );
		settings			   = imageDecodeSettings_t( );
		settings.maximumPixels = 3;
		Check( !R_DecodeTgaMemory( encoded.Ptr( ), encoded.Num( ), rgba, width, height, settings, diagnostic ) &&
				   diagnostic.error == IMAGE_DECODE_MEMORY_LIMIT && rgba.Num( ) == 0,
			   "TGA pixel limit ignored" );
		settings = imageDecodeSettings_t( );
		for ( int length = 0; length < encoded.Num( ); ++length ) {
			Check( !R_DecodeTgaMemory( encoded.Ptr( ), size_t( length ), rgba, width, height, settings, diagnostic ) &&
					   rgba.Num( ) == 0 && width == 0 && height == 0,
				   "truncated TGA accepted or retained pixels" );
		}
		Check( !R_DecodeTgaMemory( encoded.Ptr( ), encoded.Num( ), encoded, width, height, settings, diagnostic ) &&
				   encoded.Num( ) == original.Num( ) && memcmp( encoded.Ptr( ), original.Ptr( ), encoded.Num( ) ) == 0,
			   "aliased TGA input changed" );
	}
	byte repeated[ 22 ] = { 0 };
	repeated[ 2 ]		= 11;
	repeated[ 12 ]		= 128;
	repeated[ 14 ]		= 2;
	repeated[ 16 ]		= 8;
	repeated[ 17 ]		= 32;
	repeated[ 18 ]		= 255;
	repeated[ 19 ]		= 17;
	repeated[ 20 ]		= 255;
	repeated[ 21 ]		= 29;
	idList<byte>			rgba;
	int						width;
	int						height;
	imageDecodeDiagnostic_t diagnostic;
	Check(
		R_DecodeTgaMemory( repeated, sizeof( repeated ), rgba, width, height, imageDecodeSettings_t( ), diagnostic ) &&
			rgba.Num( ) == 1024 && rgba[ 0 ] == 17 && rgba[ 512 ] == 29 && rgba[ 1023 ] == 255,
		"maximum RLE runs or row boundaries failed" );
	imageDecodeSettings_t cancelled;
	int					  remaining = 3;
	cancelled.cancelled				= CancelTga;
	cancelled.context				= &remaining;
	Check( !R_DecodeTgaMemory( repeated, sizeof( repeated ), rgba, width, height, cancelled, diagnostic ) &&
			   diagnostic.error == IMAGE_DECODE_CANCELLED && rgba.Num( ) == 0 && width == 0 && height == 0,
		   "mid-packet TGA cancellation retained partial pixels" );
	repeated[ 12 ] = 127;
	Check(
		!R_DecodeTgaMemory( repeated, sizeof( repeated ), rgba, width, height, imageDecodeSettings_t( ), diagnostic ) &&
			diagnostic.error == IMAGE_DECODE_MALFORMED && rgba.Num( ) == 0,
		"overflowing RLE packet accepted" );
	repeated[ 1 ] = 1;
	Check(
		!R_DecodeTgaMemory( repeated, sizeof( repeated ), rgba, width, height, imageDecodeSettings_t( ), diagnostic ) &&
			diagnostic.error == IMAGE_DECODE_UNSUPPORTED,
		"palette was silently decoded as grayscale" );
	byte rgb[ 24 ]		= { 0 };
	rgb[ 2 ]			= 2;
	rgb[ 12 ]			= 2;
	rgb[ 14 ]			= 1;
	rgb[ 16 ]			= 24;
	rgb[ 17 ]			= 32;
	const byte bgr[ 6 ] = { 30, 20, 10, 70, 60, 50 };
	memcpy( rgb + 18, bgr, sizeof( bgr ) );
	Check( R_DecodeTgaMemory( rgb, sizeof( rgb ), rgba, width, height, imageDecodeSettings_t( ), diagnostic ) &&
			   rgba.Num( ) == 8 && rgba[ 0 ] == 10 && rgba[ 4 ] == 50 && rgba[ 3 ] == 255 && rgba[ 7 ] == 255,
		   "24-bit TGA channel conversion failed" );
	return failures;
}
