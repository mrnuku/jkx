// Copyright (C) 2026 JKX
// Diagnostic-only CPU counterpart of lightgrid_indirect.fs.
#pragma once

#include "LightGridLayout.h"
#include <math.h>

namespace oq4grid {

struct cpuAtlas_t {
	int			width;
	int			height;
	const void *context;
	void ( *texel )( const void *, int, int, float * );
};

struct cpuGrid_t {
	int		   layout;
	int		   bounds[ 3 ];
	int		   tileSize;
	int		   border;
	float	   origin[ 3 ];
	float	   spacing[ 3 ];
	float	   relocationDistance;
	float	   visibilityDistance;
	float	   visibilityFloor;
	float	   gamma;
	cpuAtlas_t irradiance;
	cpuAtlas_t visibility;
	cpuAtlas_t relocation;
};

struct cpuSample_t {
	float rgb[ 3 ]	  = { };
	float validWeight = 0;
};

inline float CpuClamp( float v, float lo, float hi ) {
	return fminf( hi, fmaxf( lo, v ) );
}

inline void CpuOct( const float n[ 3 ], float uv[ 2 ] ) {
	const float length = fmaxf( fabsf( n[ 0 ] ) + fabsf( n[ 1 ] ) + fabsf( n[ 2 ] ), 0.0001f );
	for ( int axis = 0; axis < 2; ++axis ) {
		float component = n[ axis ] / length;
		if ( n[ 2 ] < 0 ) {
			component = ( 1 - fabsf( n[ 1 - axis ] / length ) ) * ( component < 0 ? -1 : 1 );
		}
		uv[ axis ] = 0.5f + 0.5f * component;
	}
}

inline void CpuBilinear( const cpuAtlas_t &atlas, float x, float y, float color[ 3 ] ) {
	x			   = CpuClamp( x - 0.5f, 0, float( atlas.width - 1 ) );
	y			   = CpuClamp( y - 0.5f, 0, float( atlas.height - 1 ) );
	const int	x0 = int( x );
	const int	y0 = int( y );
	const float fx = x - x0;
	const float fy = y - y0;
	for ( int channel = 0; channel < 3; ++channel ) {
		color[ channel ] = 0;
	}
	for ( int row = 0; row < 2; ++row ) {
		for ( int column = 0; column < 2; ++column ) {
			const int ix = x0 + int( column != 0 && x0 < atlas.width - 1 );
			const int iy = y0 + int( row != 0 && y0 < atlas.height - 1 );
			float	  value[ 3 ];
			atlas.texel( atlas.context, ix, iy, value );
			const float weight = ( column != 0 ? fx : 1 - fx ) * ( row != 0 ? fy : 1 - fy );
			for ( int channel = 0; channel < 3; ++channel ) {
				color[ channel ] += weight * value[ channel ];
			}
		}
	}
}

inline float CpuVisibility( const cpuGrid_t &grid, const float moments[ 3 ], float distance, float normalFacing ) {
	if ( moments[ 2 ] <= 0.001f ) {
		return 1;
	}
	const float maximum = fmaxf( grid.visibilityDistance, 1 );
	const float mean	= moments[ 0 ] * maximum;
	const float bias	= 3.0f * ( 0.25f + 0.75f * fmaxf( normalFacing, 0 ) );
	const float delta	= fmaxf( distance - bias, 0 ) - mean;
	if ( delta <= 0 ) {
		return 1;
	}
	const float variance = fmaxf( moments[ 1 ] * maximum * maximum - mean * mean, maximum * maximum * 0.000025f );
	const float c		 = variance / ( variance + delta * delta );
	return CpuClamp( c * c, grid.visibilityFloor, 1 );
}

inline bool CpuGridDimensions( const cpuGrid_t &grid ) {
	if ( ( grid.layout != 0 && grid.layout != 1 ) || grid.tileSize < 2 || grid.tileSize > ATLAS_SIZE ||
		 !( grid.visibilityFloor >= 0 && grid.visibilityFloor <= 1 ) || !( grid.gamma >= 0.25f && grid.gamma <= 4 ) ||
		 !( grid.relocationDistance >= 0 && grid.relocationDistance <= 1048576 ) ||
		 !( grid.visibilityDistance > 0 && grid.visibilityDistance <= 1048576 ) ) {
		return false;
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( grid.bounds[ axis ] < 1 || grid.bounds[ axis ] > ATLAS_SIZE ) {
			return false;
		}
	}
	const int columns = Columns( grid.layout, grid.bounds, grid.tileSize );
	const int rows	  = Rows( grid.layout, grid.bounds, grid.tileSize );
	return columns > 0 && rows > 0 && grid.tileSize > 1 && grid.border >= 0 && grid.border < grid.tileSize &&
		   columns <= ATLAS_SIZE / grid.tileSize && rows <= ATLAS_SIZE / grid.tileSize &&
		   grid.irradiance.width == columns * grid.tileSize && grid.irradiance.height == rows * grid.tileSize &&
		   grid.visibility.width == grid.irradiance.width && grid.visibility.height == grid.irradiance.height &&
		   grid.relocation.width == columns && grid.relocation.height == rows && grid.irradiance.texel != nullptr &&
		   grid.visibility.texel != nullptr && grid.relocation.texel != nullptr;
}

inline bool SampleOwningGrid( const cpuGrid_t &grid, const float point[ 3 ], const float normal[ 3 ],
							  cpuSample_t &out ) {
	out = cpuSample_t( );
	if ( !CpuGridDimensions( grid ) ) {
		return false;
	}
	int	  base[ 3 ];
	float fraction[ 3 ];
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( !( grid.spacing[ axis ] > 0 ) ) {
			return false;
		}
		const float cell = CpuClamp( ( point[ axis ] - grid.origin[ axis ] ) / grid.spacing[ axis ], 0,
									 float( grid.bounds[ axis ] - 1 ) );
		base[ axis ]	 = int( cell );
		fraction[ axis ] = cell - base[ axis ];
	}
	float oct[ 2 ];
	CpuOct( normal, oct );
	const float active = float( grid.tileSize - grid.border );
	for ( int corner = 0; corner < 8; ++corner ) {
		int	  cell[ 3 ];
		float weight = 1;
		for ( int axis = 0; axis < 3; ++axis ) {
			const bool next = ( corner & ( 1 << axis ) ) != 0;
			weight *= next ? fraction[ axis ] : 1 - fraction[ axis ];
			cell[ axis ] = base[ axis ] + int( next );
		}
		if ( weight <= 0 ) {
			continue;
		}
		int column;
		int row;
		Tile( grid.layout, grid.bounds, cell[ 0 ], cell[ 1 ], cell[ 2 ], grid.tileSize, column, row );
		const float left = float( column * grid.tileSize ) + grid.border * 0.5f;
		const float top	 = float( row * grid.tileSize ) + grid.border * 0.5f;
		float		color[ 3 ];
		CpuBilinear( grid.irradiance, left + oct[ 0 ] * active, top + oct[ 1 ] * active, color );
		float brightness = 0;
		for ( int channel = 0; channel < 3; ++channel ) {
			color[ channel ] = powf( fmaxf( color[ channel ], 0 ), grid.gamma );
			brightness += color[ channel ];
		}
		if ( brightness < 0.0001f ) {
			continue;
		}
		float moved[ 3 ];
		float delta[ 3 ];
		float squaredDistance = 0;
		grid.relocation.texel( grid.relocation.context, column, row, moved );
		for ( int axis = 0; axis < 3; ++axis ) {
			const float relocation = ( moved[ axis ] * 255 - 128 ) * ( grid.relocationDistance / 127 );
			const float probe	   = grid.origin[ axis ] + cell[ axis ] * grid.spacing[ axis ] + relocation;
			delta[ axis ]		   = point[ axis ] - probe;
			squaredDistance += delta[ axis ] * delta[ axis ];
		}
		const float distance = sqrtf( squaredDistance );
		float		direction[ 3 ];
		float		facing = 0;
		for ( int axis = 0; axis < 3; ++axis ) {
			direction[ axis ] = distance > 0.001f ? delta[ axis ] / distance : normal[ axis ];
			facing -= normal[ axis ] * direction[ axis ];
		}
		float visibilityOct[ 2 ];
		CpuOct( direction, visibilityOct );
		float moments[ 3 ];
		CpuBilinear( grid.visibility, left + visibilityOct[ 0 ] * active, top + visibilityOct[ 1 ] * active, moments );
		const float visible = CpuVisibility( grid, moments, distance, facing );
		for ( int channel = 0; channel < 3; ++channel ) {
			out.rgb[ channel ] += color[ channel ] * weight * visible;
		}
		out.validWeight += weight;
	}
	if ( out.validWeight > 0 && out.validWeight < 0.9999f ) {
		for ( int channel = 0; channel < 3; ++channel ) {
			out.rgb[ channel ] /= out.validWeight;
		}
	}
	return true;
}

} // namespace oq4grid
