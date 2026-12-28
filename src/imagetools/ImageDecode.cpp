// Copyright (C) 2026 JKX
#include "ImageTools.h"
#include "JpegMemoryBudget.h"
#include "../idlib/containers/List.h"
#include <setjmp.h>
extern "C" {
#include "../external/jpeg-6/jpeglib.h"
#include "../external/jpeg-6/jerror.h"
}

namespace {
struct jpegDecodeContext_t;

struct jpegDecodeError_t {
	jpeg_error_mgr		 base;
	jmp_buf				 recovery;
	jpegDecodeContext_t *context;
};

struct jpegDecodeContext_t {
	jpeg_decompress_struct		 codec;
	jpegDecodeError_t			 error;
	jpeg_source_mgr				 source;
	jpeg_progress_mgr			 progress;
	const imageDecodeSettings_t *settings;
	imageDecodeDiagnostic_t		*diagnostic;
	size_t						 liveBytes;
};

static void DecodeError( j_common_ptr codec ) {
	jpegDecodeError_t *error				 = reinterpret_cast<jpegDecodeError_t *>( codec->err );
	error->context->diagnostic->codecMessage = codec->err->msg_code;
	if ( error->context->diagnostic->error == IMAGE_DECODE_OK ) {
		error->context->diagnostic->error =
			codec->err->msg_code == JERR_OUT_OF_MEMORY ? IMAGE_DECODE_MEMORY_LIMIT : IMAGE_DECODE_MALFORMED;
	}
	longjmp( error->recovery, 1 );
}

static jpegDecodeContext_t *ManagedContext( j_common_ptr codec ) {
	return codec != NULL && codec->err != NULL && codec->err->error_exit == DecodeError
			   ? reinterpret_cast<jpegDecodeError_t *>( codec->err )->context
			   : NULL;
}

static void AbortDecode( jpegDecodeContext_t *context, imageDecodeError_t error ) {
	context->diagnostic->error = error;
	longjmp( context->error.recovery, 1 );
}

static void StepDecode( jpegDecodeContext_t *context, uint64_t work ) {
	if ( context->settings->cancelled != NULL && context->settings->cancelled( context->settings->context ) ) {
		AbortDecode( context, IMAGE_DECODE_CANCELLED );
	}
	if ( work > context->settings->maximumWork - context->diagnostic->work ) {
		AbortDecode( context, IMAGE_DECODE_WORK_LIMIT );
	}
	context->diagnostic->work += work;
}

static void DecodeMessage( j_common_ptr codec, int level ) {
	if ( level < 0 ) {
		ManagedContext( codec )->diagnostic->codecMessage = codec->err->msg_code;
		AbortDecode( ManagedContext( codec ), IMAGE_DECODE_MALFORMED );
	}
}

static void DecodeInitSource( j_decompress_ptr codec ) {
	( void )codec;
}

static boolean DecodeFillSource( j_decompress_ptr codec ) {
	AbortDecode( ManagedContext( reinterpret_cast<j_common_ptr>( codec ) ), IMAGE_DECODE_TRUNCATED );
	return FALSE;
}

static void DecodeSkipSource( j_decompress_ptr codec, long bytes ) {
	if ( bytes <= 0 ) {
		return;
	}
	if ( uint64_t( bytes ) > codec->src->bytes_in_buffer ) {
		AbortDecode( ManagedContext( reinterpret_cast<j_common_ptr>( codec ) ), IMAGE_DECODE_TRUNCATED );
	}
	codec->src->next_input_byte += size_t( bytes );
	codec->src->bytes_in_buffer -= size_t( bytes );
}

static void DecodeProgress( j_common_ptr codec ) {
	jpegDecodeContext_t *context = ManagedContext( codec );
	const uint64_t		 width	 = context->codec.image_width != 0 ? context->codec.image_width : 1;
	StepDecode( context, width * 8 );
}
} // namespace

bool ImageTools_JpegReserveMemory( jpeg_common_struct *codec, size_t bytes ) {
	jpegDecodeContext_t *context = ManagedContext( codec );
	if ( context == NULL ) {
		return true;
	}
	if ( bytes > context->settings->memoryLimit - context->liveBytes ) {
		return false;
	}
	context->liveBytes += bytes;
	if ( context->liveBytes > context->diagnostic->peakWorkingBytes ) {
		context->diagnostic->peakWorkingBytes = context->liveBytes;
	}
	return true;
}

void ImageTools_JpegReleaseMemory( jpeg_common_struct *codec, size_t bytes ) {
	jpegDecodeContext_t *context = ManagedContext( codec );
	if ( context != NULL ) {
		context->liveBytes -= bytes;
	}
}

bool R_DecodeJpegMemory( const byte *encoded, size_t length, idList<byte> &rgba, int &width, int &height,
						 const imageDecodeSettings_t &settings, imageDecodeDiagnostic_t &diagnostic ) {
	diagnostic = imageDecodeDiagnostic_t( );
	width	   = 0;
	height	   = 0;
	// Avoid freeing a caller's encoded input through an aliased output list.
	if ( encoded != NULL && rgba.NumAllocated( ) != 0 ) {
		const uintptr_t input  = reinterpret_cast<uintptr_t>( encoded );
		const uintptr_t output = reinterpret_cast<uintptr_t>( rgba.Ptr( ) );
		if ( input >= output ? input - output < size_t( rgba.NumAllocated( ) ) : output - input < length ) {
			diagnostic.error = IMAGE_DECODE_BAD_INPUT;
			return false;
		}
	}
	rgba.Clear( );
	if ( encoded == NULL || length < 2 || length > 64u * 1024u * 1024u || settings.maximumDimension < 1 ||
		 settings.maximumDimension > 32768 || settings.maximumPixels > 64u * 1024u * 1024u ) {
		diagnostic.error = IMAGE_DECODE_BAD_INPUT;
		return false;
	}
	const size_t base = length + sizeof( jpegDecodeContext_t ) + 65536;
	if ( base > settings.memoryLimit ) {
		diagnostic.error = IMAGE_DECODE_MEMORY_LIMIT;
		return false;
	}
	// Keep mutable recovery state off the setjmp stack. No C++ object lifetime
	// is crossed by a codec error, cancellation or resource-limit longjmp.
	jpegDecodeContext_t *const context =
		static_cast<jpegDecodeContext_t *>( R_ClearedStaticAlloc( sizeof( jpegDecodeContext_t ) ) );
	context->settings				 = &settings;
	context->diagnostic				 = &diagnostic;
	context->liveBytes				 = base;
	diagnostic.peakWorkingBytes		 = base;
	context->error.context			 = context;
	context->codec.err				 = jpeg_std_error( &context->error.base );
	context->error.base.error_exit	 = DecodeError;
	context->error.base.emit_message = DecodeMessage;
	if ( setjmp( context->error.recovery ) != 0 ) {
		jpeg_destroy_decompress( &context->codec );
		R_StaticFree( context );
		rgba.Clear( );
		return false;
	}
	StepDecode( context, uint64_t( length ) );
	jpeg_create_decompress( &context->codec );
	context->source.init_source		   = DecodeInitSource;
	context->source.fill_input_buffer  = DecodeFillSource;
	context->source.skip_input_data	   = DecodeSkipSource;
	context->source.resync_to_restart  = jpeg_resync_to_restart;
	context->source.term_source		   = DecodeInitSource;
	context->source.next_input_byte	   = encoded;
	context->source.bytes_in_buffer	   = length;
	context->codec.src				   = &context->source;
	context->progress.progress_monitor = DecodeProgress;
	context->codec.progress			   = &context->progress;
	if ( jpeg_read_header( &context->codec, TRUE ) != JPEG_HEADER_OK ) {
		AbortDecode( context, IMAGE_DECODE_MALFORMED );
	}
	const uint64_t pixels = uint64_t( context->codec.image_width ) * context->codec.image_height;
	if ( context->codec.image_width < 1 || context->codec.image_height < 1 ||
		 context->codec.image_width > unsigned( settings.maximumDimension ) ||
		 context->codec.image_height > unsigned( settings.maximumDimension ) || pixels > settings.maximumPixels ) {
		AbortDecode( context, IMAGE_DECODE_MEMORY_LIMIT );
	}
	if ( context->codec.jpeg_color_space != JCS_YCbCr && context->codec.jpeg_color_space != JCS_GRAYSCALE ) {
		AbortDecode( context, IMAGE_DECODE_UNSUPPORTED );
	}
	if ( !ImageTools_JpegReserveMemory( reinterpret_cast<j_common_ptr>( &context->codec ), size_t( pixels * 4 ) ) ) {
		AbortDecode( context, IMAGE_DECODE_MEMORY_LIMIT );
	}
	rgba.SetGranularity( 1 );
	rgba.SetNum( int( pixels * 4 ) );
	const bool grayscale		   = context->codec.jpeg_color_space == JCS_GRAYSCALE;
	context->codec.out_color_space = grayscale ? JCS_GRAYSCALE : JCS_RGB;
	if ( !jpeg_start_decompress( &context->codec ) || context->codec.output_components != ( grayscale ? 1 : 4 ) ||
		 context->codec.output_width != context->codec.image_width ||
		 context->codec.output_height != context->codec.image_height ) {
		AbortDecode( context, IMAGE_DECODE_UNSUPPORTED );
	}
	while ( context->codec.output_scanline < context->codec.output_height ) {
		StepDecode( context, context->codec.output_width );
		JSAMPROW row = rgba.Ptr( ) + size_t( context->codec.output_scanline ) * context->codec.output_width * 4;
		if ( jpeg_read_scanlines( &context->codec, &row, 1 ) != 1 ) {
			AbortDecode( context, IMAGE_DECODE_TRUNCATED );
		}
		for ( int column = int( context->codec.output_width ) - 1; column >= 0; --column ) {
			if ( grayscale ) {
				const byte value	  = row[ column ];
				row[ column * 4 ]	  = value;
				row[ column * 4 + 1 ] = value;
				row[ column * 4 + 2 ] = value;
			}
			row[ column * 4 + 3 ] = 255;
		}
	}
	if ( !jpeg_finish_decompress( &context->codec ) ) {
		AbortDecode( context, IMAGE_DECODE_TRUNCATED );
	}
	const int decodedWidth	= int( context->codec.output_width );
	const int decodedHeight = int( context->codec.output_height );
	jpeg_destroy_decompress( &context->codec );
	R_StaticFree( context );
	width  = decodedWidth;
	height = decodedHeight;
	return true;
}

namespace {
static bool TgaFailure( idList<byte> &rgba, imageDecodeDiagnostic_t &diagnostic, imageDecodeError_t error ) {
	rgba.Clear( );
	diagnostic.error = error;
	return false;
}

static bool TgaStep( idList<byte> &rgba, const imageDecodeSettings_t &settings, imageDecodeDiagnostic_t &diagnostic,
					 uint64_t work ) {
	if ( settings.cancelled != NULL && settings.cancelled( settings.context ) ) {
		return TgaFailure( rgba, diagnostic, IMAGE_DECODE_CANCELLED );
	}
	if ( work > settings.maximumWork - diagnostic.work ) {
		return TgaFailure( rgba, diagnostic, IMAGE_DECODE_WORK_LIMIT );
	}
	diagnostic.work += work;
	return true;
}
} // namespace

bool R_DecodeTgaMemory( const byte *encoded, size_t length, idList<byte> &rgba, int &width, int &height,
						const imageDecodeSettings_t &settings, imageDecodeDiagnostic_t &diagnostic ) {
	diagnostic = imageDecodeDiagnostic_t( );
	width	   = 0;
	height	   = 0;
	if ( encoded != NULL && rgba.NumAllocated( ) != 0 ) {
		const uintptr_t input  = reinterpret_cast<uintptr_t>( encoded );
		const uintptr_t output = reinterpret_cast<uintptr_t>( rgba.Ptr( ) );
		if ( input >= output ? input - output < size_t( rgba.NumAllocated( ) ) : output - input < length ) {
			diagnostic.error = IMAGE_DECODE_BAD_INPUT;
			return false;
		}
	}
	rgba.Clear( );
	if ( encoded == NULL || length < 18 || length > 64u * 1024u * 1024u || settings.maximumDimension < 1 ||
		 settings.maximumDimension > 32768 || settings.maximumPixels > 64u * 1024u * 1024u ) {
		return TgaFailure( rgba, diagnostic, IMAGE_DECODE_BAD_INPUT );
	}
	const int  type		  = encoded[ 2 ];
	const bool grayscale  = type == 3 || type == 11;
	const bool rle		  = type == 10 || type == 11;
	const int  pixelBytes = encoded[ 16 ] / 8;
	if ( encoded[ 1 ] != 0 || ( type != 2 && type != 3 && type != 10 && type != 11 ) ||
		 ( grayscale ? encoded[ 16 ] != 8 : encoded[ 16 ] != 24 && encoded[ 16 ] != 32 ) ||
		 ( encoded[ 17 ] & 192 ) != 0 ) {
		return TgaFailure( rgba, diagnostic, IMAGE_DECODE_UNSUPPORTED );
	}
	const int	   columns = encoded[ 12 ] | ( int( encoded[ 13 ] ) << 8 );
	const int	   rows	   = encoded[ 14 ] | ( int( encoded[ 15 ] ) << 8 );
	const uint64_t pixels  = uint64_t( columns ) * uint64_t( rows );
	if ( columns < 1 || rows < 1 || columns > settings.maximumDimension || rows > settings.maximumDimension ||
		 pixels > settings.maximumPixels ) {
		return TgaFailure( rgba, diagnostic, IMAGE_DECODE_MEMORY_LIMIT );
	}
	const uint64_t workingBytes = uint64_t( length ) + pixels * 4 + 65536;
	if ( workingBytes > settings.memoryLimit ) {
		return TgaFailure( rgba, diagnostic, IMAGE_DECODE_MEMORY_LIMIT );
	}
	diagnostic.peakWorkingBytes = size_t( workingBytes );
	if ( !TgaStep( rgba, settings, diagnostic, uint64_t( length ) ) ) {
		return false;
	}
	size_t at = 18u + encoded[ 0 ];
	if ( at > length ) {
		return TgaFailure( rgba, diagnostic, IMAGE_DECODE_TRUNCATED );
	}
	rgba.SetGranularity( 1 );
	rgba.SetNum( int( pixels * 4 ) );
	uint64_t written = 0;
	while ( written < pixels ) {
		int	 count	= pixels - written < 128 ? int( pixels - written ) : 128;
		bool repeat = false;
		if ( rle ) {
			if ( at == length ) {
				return TgaFailure( rgba, diagnostic, IMAGE_DECODE_TRUNCATED );
			}
			const byte packet = encoded[ at++ ];
			count			  = ( packet & 127 ) + 1;
			repeat			  = ( packet & 128 ) != 0;
			if ( uint64_t( count ) > pixels - written ) {
				return TgaFailure( rgba, diagnostic, IMAGE_DECODE_MALFORMED );
			}
		}
		if ( !TgaStep( rgba, settings, diagnostic, uint64_t( count ) ) ) {
			return false;
		}
		byte color[ 4 ];
		for ( int i = 0; i < count; ++i ) {
			if ( i == 0 || !repeat ) {
				if ( size_t( pixelBytes ) > length - at ) {
					return TgaFailure( rgba, diagnostic, IMAGE_DECODE_TRUNCATED );
				}
				color[ 0 ] = encoded[ at + ( grayscale ? 0 : 2 ) ];
				color[ 1 ] = encoded[ at + ( grayscale ? 0 : 1 ) ];
				color[ 2 ] = encoded[ at ];
				color[ 3 ] = pixelBytes == 4 ? encoded[ at + 3 ] : 255;
				at += size_t( pixelBytes );
			}
			const int sourceRow			= int( written / uint64_t( columns ) );
			const int sourceColumn		= int( written % uint64_t( columns ) );
			const int destinationRow	= ( encoded[ 17 ] & 32 ) != 0 ? sourceRow : rows - 1 - sourceRow;
			const int destinationColumn = ( encoded[ 17 ] & 16 ) != 0 ? columns - 1 - sourceColumn : sourceColumn;
			byte	 *destination		= rgba.Ptr( ) + ( size_t( destinationRow ) * columns + destinationColumn ) * 4;
			memcpy( destination, color, 4 );
			++written;
		}
	}
	width  = columns;
	height = rows;
	return true;
}
