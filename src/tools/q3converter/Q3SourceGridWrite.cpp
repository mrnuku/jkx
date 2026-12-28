// Copyright (C) 2026 JKX
#include "Q3SourceGridWrite.h"
#include "../../framework/File.h"
#include "../../idlib/math/Math.h"
#include "../../renderer/LightGridLayout.h"
#include <string.h>

namespace q3converter {

static const int SOURCE_GRID_TILE		 = 8;
static const int SOURCE_GRID_BORDER		 = 2;
static const int SOURCE_GRID_AREA_LIMIT	 = 16384;
static const int SOURCE_GRID_TOTAL_LIMIT = 65536;

static bool PollGridWrite( const bspSettings_t &limits ) {
	return limits.cancelled == NULL || !limits.cancelled( limits.context );
}

static bool AlignSourceGridArea( const procAreaBounds_t &bounds, sourceGridAreaPlan_t &plan ) {
	int64_t count = 1;
	for ( int axis = 0; axis < 3; ++axis ) {
		const float size  = plan.spacing[ axis ];
		const float lower = bounds.minimum[ axis ];
		const float upper = bounds.maximum[ axis ];
		if ( !bspView_t::FloatIsFinite( lower ) || !bspView_t::FloatIsFinite( upper ) || lower > upper ||
			 !bspView_t::FloatIsFinite( size ) || size <= 0 ) {
			return false;
		}

		// Match LightGrid_AlignAxis in the renderer. The loaded grid is checked
		// against this alignment before the renderer will use it.
		float first = size * idMath::Ceil( lower / size );
		float last	= size * idMath::Floor( upper / size );
		if ( last < first ) {
			first = size * idMath::Floor( ( ( lower + upper ) * 0.5f ) / size );
			last  = first;
		}
		const float span = ( last - first ) / size;
		if ( !bspView_t::FloatIsFinite( first ) || !( span >= 0 && span < 16000000 ) ) {
			return false;
		}
		plan.origin[ axis ]		= first;
		plan.dimensions[ axis ] = idMath::FtoiFast( span ) + 1;
		if ( count <= INT32_MAX ) {
			count *= plan.dimensions[ axis ];
		}
	}
	plan.probeCount = count <= INT32_MAX ? int( count ) : INT32_MAX;
	return true;
}

static bool CoarsenSourceGridArea( const procAreaBounds_t &bounds, sourceGridAreaPlan_t &plan ) {
	int axis = 0;
	for ( int candidate = 1; candidate < 3; ++candidate ) {
		if ( plan.dimensions[ candidate ] > plan.dimensions[ axis ] ) {
			axis = candidate;
		}
	}
	plan.spacing[ axis ] *= 2;
	return AlignSourceGridArea( bounds, plan );
}

bool PlanSourceAmbientGrid( const idList<procAreaBounds_t> &bounds, const sourceGridLayout_t &source, int totalBudget,
							const bspSettings_t &limits, idList<sourceGridAreaPlan_t> &plans ) {
	plans.Clear( );
	if ( bounds.Num( ) <= 0 || bounds.Num( ) > totalBudget || bounds.Num( ) > procAreaView_t::MAX_AREAS ||
		 totalBudget > SOURCE_GRID_TOTAL_LIMIT ||
		 uint64_t( bounds.Num( ) ) * sizeof( sourceGridAreaPlan_t ) > limits.memoryLimit ) {
		return false;
	}
	idList<sourceGridAreaPlan_t> staged;
	staged.SetNum( bounds.Num( ) );
	int		 total = 0;
	uint64_t work  = limits.maximumReferences;
	for ( int area = 0; area < bounds.Num( ); ++area ) {
		if ( work == 0 || !bounds[ area ].hasVertices || !PollGridWrite( limits ) ) {
			return false;
		}
		--work;
		sourceGridAreaPlan_t &plan = staged[ area ];
		for ( int axis = 0; axis < 3; ++axis ) {
			plan.spacing[ axis ] = source.spacing[ axis ];
		}
		if ( !AlignSourceGridArea( bounds[ area ], plan ) ) {
			return false;
		}
		while ( plan.probeCount > SOURCE_GRID_AREA_LIMIT ) {
			if ( work == 0 || !PollGridWrite( limits ) || !CoarsenSourceGridArea( bounds[ area ], plan ) ) {
				return false;
			}
			--work;
		}
		total += plan.probeCount;
	}
	while ( total > totalBudget ) {
		if ( work < uint64_t( staged.Num( ) ) ) {
			return false;
		}
		work -= uint64_t( staged.Num( ) );
		int largest = 0;
		for ( int area = 1; area < staged.Num( ); ++area ) {
			if ( staged[ area ].probeCount > staged[ largest ].probeCount ) {
				largest = area;
			}
		}
		sourceGridAreaPlan_t &plan	= staged[ largest ];
		const int			  prior = plan.probeCount;
		if ( !PollGridWrite( limits ) || prior <= 1 || !CoarsenSourceGridArea( bounds[ largest ], plan ) ) {
			return false;
		}
		total += plan.probeCount - prior;
	}
	plans.Swap( staged );
	return true;
}

static bool WriteGridTgaHeader( idFile &file, int width, int height ) {
	unsigned char bytes[ 18 ] = { };
	bytes[ 2 ]				  = 2;
	bytes[ 12 ]				  = static_cast<unsigned char>( width );
	bytes[ 13 ]				  = static_cast<unsigned char>( width >> 8 );
	bytes[ 14 ]				  = static_cast<unsigned char>( height );
	bytes[ 15 ]				  = static_cast<unsigned char>( height >> 8 );
	bytes[ 16 ]				  = 24;
	bytes[ 17 ]				  = 32;
	return file.Write( bytes, sizeof( bytes ) ) == sizeof( bytes );
}

bool WriteSourceAmbientArea( const sourceGridView_t &source, const procAreaView_t &ownership, int area,
							 const sourceGridAreaPlan_t &plan, const bspSettings_t &limits, uint64_t &remainingWork,
							 idFile &metadata, idFile &ambient, idFile &visibility, idFile &position,
							 sourceGridAreaStats_t &stats ) {
	stats = sourceGridAreaStats_t( );
	if ( source.Error( ) != SOURCE_GRID_OK || area < 0 || area >= ownership.AreaCount( ) || plan.probeCount < 1 ||
		 plan.probeCount > SOURCE_GRID_AREA_LIMIT || limits.maximumDepth < 1 ||
		 oq4grid::LinearProbeCount( plan.dimensions ) != plan.probeCount || !PollGridWrite( limits ) ) {
		return false;
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( plan.dimensions[ axis ] <= 0 || !bspView_t::FloatIsFinite( plan.origin[ axis ] ) ||
			 !bspView_t::FloatIsFinite( plan.spacing[ axis ] ) || plan.spacing[ axis ] <= 0 ) {
			return false;
		}
	}
	const int	   columns	  = oq4grid::Columns( 1, plan.dimensions, SOURCE_GRID_TILE );
	const int	   rows		  = oq4grid::Rows( 1, plan.dimensions, SOURCE_GRID_TILE );
	const int	   width	  = columns * SOURCE_GRID_TILE;
	const int	   height	  = rows * SOURCE_GRID_TILE;
	const uint64_t work		  = uint64_t( plan.probeCount ) * ( uint64_t( limits.maximumDepth ) + 8 );
	const int	   colorBytes = columns * rows * 3;
	const int	   rowBytes	  = width * 3;
	if ( width > oq4grid::ATLAS_SIZE || height > oq4grid::ATLAS_SIZE ||
		 uint64_t( colorBytes ) + uint64_t( rowBytes ) * 2 > limits.memoryLimit || work > remainingWork ) {
		return false;
	}
	remainingWork -= work;
	idList<unsigned char> colors;
	colors.SetNum( colorBytes );
	memset( colors.Ptr( ), 0, colorBytes );
	if ( metadata.WriteFloatString(
			 "lightGridPoints {\n%d %d %d %d\n( %f %f %f )\n( %f %f %f )\n%d %d %d\natlasLayout 1\n", area,
			 plan.probeCount, SOURCE_GRID_TILE, SOURCE_GRID_BORDER, plan.origin[ 0 ], plan.origin[ 1 ],
			 plan.origin[ 2 ], plan.spacing[ 0 ], plan.spacing[ 1 ], plan.spacing[ 2 ], plan.dimensions[ 0 ],
			 plan.dimensions[ 1 ], plan.dimensions[ 2 ] ) <= 0 ) {
		return false;
	}
	sourceGridAreaStats_t staged;
	for ( int probe = 0; probe < plan.probeCount; ++probe ) {
		if ( ( probe & 255 ) == 0 && !PollGridWrite( limits ) ) {
			return false;
		}
		const int	 x			= probe % plan.dimensions[ 0 ];
		const int	 yz			= probe / plan.dimensions[ 0 ];
		const int	 y			= yz % plan.dimensions[ 1 ];
		const int	 z			= yz / plan.dimensions[ 1 ];
		const double point[ 3 ] = { plan.origin[ 0 ] + x * plan.spacing[ 0 ], plan.origin[ 1 ] + y * plan.spacing[ 1 ],
									plan.origin[ 2 ] + z * plan.spacing[ 2 ] };
		sourceGridSample_t sample;
		bool			   valid = false;
		if ( ownership.AreaAt( point ) == area ) {
			if ( !source.Sample( point, sample ) ) {
				return false;
			}
			valid = sample.validWeight > 0;
		}
		if ( metadata.WriteFloatString( "%d ( %f %f %f )\n", valid ? 1 : 0, point[ 0 ], point[ 1 ], point[ 2 ] ) <=
			 0 ) {
			return false;
		}
		if ( !valid ) {
			continue;
		}
		++staged.valid;
		// Linear layout is the same X-fastest order as the metadata.
		unsigned char *bgr = colors.Ptr( ) + probe * 3;
		for ( int channel = 0; channel < 3; ++channel ) {
			const double value = sample.ambient[ channel ] * 255 + 0.5;
			bgr[ 2 - channel ] = value >= 255 ? 255 : static_cast<unsigned char>( value );
		}
		if ( bgr[ 0 ] == 0 && bgr[ 1 ] == 0 && bgr[ 2 ] == 0 ) {
			// Native indirect shaders reserve an all-zero texel for invalid probes.
			memset( bgr, 1, 3 );
			++staged.validBlack;
		}
	}
	if ( metadata.Write( "}\n", 2 ) != 2 || !WriteGridTgaHeader( ambient, width, height ) ||
		 !WriteGridTgaHeader( visibility, width, height ) || !WriteGridTgaHeader( position, columns, rows ) ) {
		return false;
	}
	idList<unsigned char> row;
	idList<unsigned char> neutral;
	row.SetNum( rowBytes );
	neutral.SetNum( rowBytes );
	memset( neutral.Ptr( ), 0, rowBytes );
	for ( int tileRow = 0; tileRow < rows; ++tileRow ) {
		if ( !PollGridWrite( limits ) ) {
			return false;
		}
		for ( int tileColumn = 0; tileColumn < columns; ++tileColumn ) {
			const unsigned char *color = colors.Ptr( ) + ( tileRow * columns + tileColumn ) * 3;
			for ( int pixel = 0; pixel < SOURCE_GRID_TILE; ++pixel ) {
				memcpy( row.Ptr( ) + ( tileColumn * SOURCE_GRID_TILE + pixel ) * 3, color, 3 );
			}
		}
		for ( int pixelRow = 0; pixelRow < SOURCE_GRID_TILE; ++pixelRow ) {
			if ( ambient.Write( row.Ptr( ), rowBytes ) != rowBytes ||
				 visibility.Write( neutral.Ptr( ), rowBytes ) != rowBytes ) {
				return false;
			}
		}
	}
	memset( neutral.Ptr( ), 128, columns * 3 );
	for ( int tileRow = 0; tileRow < rows; ++tileRow ) {
		if ( !PollGridWrite( limits ) || position.Write( neutral.Ptr( ), columns * 3 ) != columns * 3 ) {
			return false;
		}
	}
	stats = staged;
	return true;
}

} // namespace q3converter
