// Copyright (C) 2026 JKX
// Internal bridge for the bundled JPEG allocator. Ordinary image loads keep
// their existing allocation behavior; managed memory decodes enforce a budget.
#ifndef __IMAGETOOLS_JPEG_MEMORY_BUDGET_H__
#define __IMAGETOOLS_JPEG_MEMORY_BUDGET_H__
#include <stddef.h>
struct jpeg_common_struct;
bool ImageTools_JpegReserveMemory( jpeg_common_struct *codec, size_t bytes );
void ImageTools_JpegReleaseMemory( jpeg_common_struct *codec, size_t bytes );
#endif
