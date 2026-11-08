// Minimal standalone runtime surface for the actual idList template and BSP TU.
// Engine builds instead supply the normal native precompiled/common header.
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define ID_INLINE inline

// Windows GDI defines this macro in the real engine common header.
#define PLANES 14
