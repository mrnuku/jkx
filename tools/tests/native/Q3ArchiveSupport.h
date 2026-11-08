// Test-only native allocator services for the unmodified engine unzip TU.
#include "Q3BspSupport.h"
#include <errno.h>
#include <limits.h>

static inline void *Mem_Alloc( size_t bytes ) {
	return malloc( bytes );
}

static inline void *Mem_ClearedAlloc( size_t bytes ) {
	return calloc( 1, bytes );
}

static inline void Mem_Free( void *memory ) {
	free( memory );
}
