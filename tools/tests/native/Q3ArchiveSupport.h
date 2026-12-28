// Copyright (C) 2026 JKX
// Test-only native allocator services for the unmodified engine unzip TU.
// Unzip uses these headers before idMath takes ownership of INT_MIN and INT_MAX.
#include <limits>
#include <mutex>
#define Q3_ARCHIVE_USE_NATIVE_MATH
#include "Q3BspSupport.h"
#include <errno.h>
#include <limits.h>

// Native math/random headers need the common-header scalar types and vector
// declarations; their actual algorithms remain the production implementation.
typedef unsigned char byte;
typedef unsigned int  dword;
class idVec3;
class idVec4;
#include "../../../src/idlib/math/Math.h"

static inline void *Mem_Alloc( size_t bytes ) {
	return malloc( bytes );
}

static inline void *Mem_ClearedAlloc( size_t bytes ) {
	return calloc( 1, bytes );
}

static inline void Mem_Free( void *memory ) {
	free( memory );
}
