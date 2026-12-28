// Copyright (C) 2026 JKX
// Original bounded sampler for Raven RBSP v1 lighting grids.
#ifndef __Q3_CONVERTER_SOURCE_GRID_H__
#define __Q3_CONVERTER_SOURCE_GRID_H__

#include "Q3Bsp.h"

namespace q3converter {

class entityView_t;

enum sourceGridError_t {
	SOURCE_GRID_OK,
	SOURCE_GRID_BAD_SOURCE,
	SOURCE_GRID_BAD_LAYOUT,
	SOURCE_GRID_BAD_STYLE,
	SOURCE_GRID_MEMORY_LIMIT,
	SOURCE_GRID_WORK_LIMIT,
	SOURCE_GRID_CANCELLED
};

struct sourceGridCell_t {
	void Direction( double direction[ 3 ] ) const;

	unsigned char ambient[ 4 ][ 3 ];
	unsigned char direct[ 4 ][ 3 ];
	unsigned char styles[ 4 ];
	unsigned char latLong[ 2 ];
};

struct sourceGridLayout_t {
	double origin[ 3 ]	   = { };
	float  spacing[ 3 ]	   = { 64, 64, 128 };
	int	   dimensions[ 3 ] = { };
	int	   cellCount	   = 0;
};

struct sourceGridSample_t {
	double ambient[ 3 ]	  = { };
	double direct[ 3 ]	  = { };
	double direction[ 3 ] = { };
	double validWeight	  = 0;
};

class sourceGridView_t {
public:
	// The BSP and entity view must describe the same source map. Samples
	// borrow the BSP bytes, which must remain alive and immutable.
	bool Open( const bspView_t &bsp, const entityView_t &entities, const bspSettings_t &limits,
			   uint64_t &remainingWork );
	bool ReadCell( int index, sourceGridCell_t &out ) const;
	bool Sample( const double point[ 3 ], sourceGridSample_t &out ) const;

	const sourceGridLayout_t &Layout( ) const {
		return layout;
	}

	sourceGridError_t Error( ) const {
		return error;
	}

private:
	bool Fail( sourceGridError_t reason );
	const unsigned char *palette	  = NULL;
	const unsigned char *indices	  = NULL;
	int					 paletteCount = 0;
	sourceGridLayout_t	 layout;
	float				 styleScale[ 255 ][ 3 ];
	sourceGridError_t	 error = SOURCE_GRID_BAD_SOURCE;
};

} // namespace q3converter
#endif
