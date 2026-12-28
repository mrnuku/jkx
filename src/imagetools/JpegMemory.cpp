// Copyright (C) 2026 JKX
// System-memory backend for the bundled Independent JPEG Group codec.
// Preserves jmemnobs semantics, adding per-decoder accounting for memory tools.
#define JPEG_INTERNALS
extern "C" {
#include "../external/jpeg-6/jinclude.h"
#include "../external/jpeg-6/jpeglib.h"
#include "../external/jpeg-6/jmemsys.h"
#include "../external/jpeg-6/jerror.h"
}
#include "JpegMemoryBudget.h"

extern "C" void *jpeg_get_small( j_common_ptr codec, size_t bytes ) {
	if ( !ImageTools_JpegReserveMemory( codec, bytes ) ) {
		return NULL;
	}
	void *memory = malloc( bytes );
	if ( memory == NULL ) {
		ImageTools_JpegReleaseMemory( codec, bytes );
	}
	return memory;
}

extern "C" void jpeg_free_small( j_common_ptr codec, void *memory, size_t bytes ) {
	free( memory );
	ImageTools_JpegReleaseMemory( codec, bytes );
}

extern "C" void *jpeg_get_large( j_common_ptr codec, size_t bytes ) {
	return jpeg_get_small( codec, bytes );
}

extern "C" void jpeg_free_large( j_common_ptr codec, void *memory, size_t bytes ) {
	jpeg_free_small( codec, memory, bytes );
}

extern "C" long jpeg_mem_available( j_common_ptr codec, long minimum, long maximum, long allocated ) {
	( void )codec;
	( void )minimum;
	( void )allocated;
	return maximum;
}

extern "C" void jpeg_open_backing_store( j_common_ptr codec, backing_store_ptr store, long bytes ) {
	( void )store;
	( void )bytes;
	ERREXIT( codec, JERR_NO_BACKING_STORE );
}

extern "C" long jpeg_mem_init( j_common_ptr codec ) {
	( void )codec;
	return 0;
}

extern "C" void jpeg_mem_term( j_common_ptr codec ) {
	( void )codec;
}
