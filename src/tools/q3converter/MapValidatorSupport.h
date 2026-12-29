// Copyright (C) 2026 JKX
#pragma once
// Standalone converter reader. Supply only the prerequisites of idList and
// the component storage needed for world-space queries, without engine globals.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <cmath>
#include <limits.h>
#define ID_INLINE inline
using idVec3 = float[ 3 ];
