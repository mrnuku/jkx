// Copyright (C) 2026 JKX
// Standalone runtime services; the codec and idList implementation are real.
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define ID_INLINE inline
typedef unsigned char byte;
#define ID_TIME_T time_t
static const ID_TIME_T FILE_NOT_FOUND_TIMESTAMP = static_cast<ID_TIME_T>( -1 );
