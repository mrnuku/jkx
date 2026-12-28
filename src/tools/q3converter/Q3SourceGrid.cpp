// Copyright (C) 2026 JKX
#include "Q3SourceGrid.h"
#include "Q3Entities.h"
#include <float.h>
#include <math.h>
#include <string.h>

namespace q3converter {

static const int MAX_GRID_CELLS			  = 16000000;
static const int GRID_RECORD_BYTES		  = 30;
static const int MAX_GRID_PALETTE		  = 65536;
static const int GRID_STYLE_END			  = 255;
static const int GRID_STYLE_COUNT		  = 64;
static const int GRID_WORLD_STYLE_COUNT	  = 32;
static const int GRID_STYLE_PATTERN_BYTES = 64;

// Only the initial RGB letters and lengths are needed for a time-zero sample.
struct gridStyleDefault_t {
	const char *initial;
	int			length;
};

static const gridStyleDefault_t gridStyleDefaults[] = {
	{ "zzz", 1 },  { "mmm", 23 }, { "aaa", 50 }, { "mmm", 34 }, { "mmm", 12 }, { "jjj", 33 }, { "nnn", 17 },
	{ "mmm", 28 }, { "mmm", 42 }, { "aaa", 16 }, { "mmm", 25 }, { "aaa", 36 }, { "mmm", 8 },  { "aza", 23 } };

bool sourceGridView_t::Fail( sourceGridError_t reason ) {
	palette		 = NULL;
	indices		 = NULL;
	paletteCount = 0;
	layout		 = sourceGridLayout_t( );
	error		 = reason;
	return false;
}

bool sourceGridView_t::Open( const bspView_t &bsp, const entityView_t &entities, const bspSettings_t &limits,
							 uint64_t &remainingWork ) {
	Fail( SOURCE_GRID_BAD_SOURCE );
	bspModel_t world;
	if ( !bsp.IsValid( ) || !bsp.ReadModel( 0, world ) || !entities.IsValid( ) || entities.Count( ) == 0 ) {
		return false;
	}
	if ( uint64_t( bsp.FileBytes( ) ) + entities.MemoryBytes( ) + sizeof( *this ) + 1024 > limits.memoryLimit ) {
		return Fail( SOURCE_GRID_MEMORY_LIMIT );
	}
	if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
		return Fail( SOURCE_GRID_CANCELLED );
	}
	const int records = bsp.RecordCount( LUMP_LIGHT_GRID );
	const int cells	  = bsp.RecordCount( LUMP_LIGHT_ARRAY );
	if ( records < 1 || records > MAX_GRID_PALETTE || cells < 1 || cells > MAX_GRID_CELLS ) {
		return Fail( SOURCE_GRID_BAD_LAYOUT );
	}
	const int worldPairs = entities.Entity( 0 )->pairCount;
	if ( uint64_t( worldPairs ) + records > remainingWork ) {
		return Fail( SOURCE_GRID_WORK_LIMIT );
	}
	remainingWork -= uint64_t( worldPairs ) + records;
	sourceGridLayout_t staged;
	bool			   found;
	if ( !entities.Vector( 0, "gridsize", staged.spacing, found ) ) {
		return Fail( SOURCE_GRID_BAD_LAYOUT );
	}
	uint64_t product = 1;
	for ( int axis = 0; axis < 3; ++axis ) {
		const double spacing = staged.spacing[ axis ];
		if ( !( spacing > 0 && spacing <= FLT_MAX ) ) {
			return Fail( SOURCE_GRID_BAD_LAYOUT );
		}
		staged.origin[ axis ] = ceil( world.minimum[ axis ] / spacing ) * spacing;
		const double count	  = floor( ( world.maximum[ axis ] - staged.origin[ axis ] ) / spacing ) + 1;
		if ( !( count >= 1 && count <= double( MAX_GRID_CELLS / product ) ) ) {
			return Fail( SOURCE_GRID_BAD_LAYOUT );
		}
		staged.dimensions[ axis ] = int( count );
		product *= staged.dimensions[ axis ];
	}
	if ( product != uint64_t( cells ) ) {
		return Fail( SOURCE_GRID_BAD_LAYOUT );
	}

	const unsigned char *source = bsp.LumpData( LUMP_LIGHT_GRID );
	for ( int record = 0; record < records; ++record ) {
		if ( ( record & 255 ) == 0 && limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
			return Fail( SOURCE_GRID_CANCELLED );
		}
		const unsigned char *styles = source + record * GRID_RECORD_BYTES + 24;
		for ( int slot = 0; slot < 4 && styles[ slot ] != GRID_STYLE_END; ++slot ) {
			if ( styles[ slot ] >= GRID_STYLE_COUNT ) {
				return Fail( SOURCE_GRID_BAD_STYLE );
			}
		}
	}
	for ( int style = 0; style < GRID_STYLE_COUNT; ++style ) {
		for ( int channel = 0; channel < 3; ++channel ) {
			styleScale[ style ][ channel ] = 1;
		}
		if ( style == 0 || style >= GRID_WORLD_STYLE_COUNT ) {
			continue;
		}
		const uint64_t styleWork = uint64_t( worldPairs ) * 3 + 3 * GRID_STYLE_PATTERN_BYTES;
		if ( styleWork > remainingWork ) {
			return Fail( SOURCE_GRID_WORK_LIMIT );
		}
		if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
			return Fail( SOURCE_GRID_CANCELLED );
		}
		remainingWork -= styleWork;
		const int				 defaultCount = sizeof( gridStyleDefaults ) / sizeof( gridStyleDefaults[ 0 ] );
		const gridStyleDefault_t defaultStyle =
			style < defaultCount ? gridStyleDefaults[ style ] : gridStyleDefault_t{ "", 0 };
		int styleLength = -1;
		for ( int channel = 0; channel < 3; ++channel ) {
			char key[ 16 ];
			idStr::snPrintf( key, sizeof( key ), "ls_%d%c", style, "rgb"[ channel ] );
			const entityString_t *pattern = entities.Find( 0, key );
			const int			  length  = pattern != NULL ? pattern->length : defaultStyle.length;
			if ( length >= GRID_STYLE_PATTERN_BYTES || ( styleLength >= 0 && length != styleLength ) ) {
				return Fail( SOURCE_GRID_BAD_STYLE );
			}
			styleLength	 = length;
			char initial = 'z';
			if ( pattern != NULL ) {
				const char *letters = entities.StringData( *pattern );
				for ( int i = 0; i < length; ++i ) {
					if ( letters[ i ] < 'a' || letters[ i ] > 'z' ) {
						return Fail( SOURCE_GRID_BAD_STYLE );
					}
				}
				if ( length > 0 ) {
					initial = letters[ 0 ];
				}
			} else if ( defaultStyle.length > 0 ) {
				initial = defaultStyle.initial[ channel ];
			}
			const int value				   = int( float( initial - 'a' ) / 25.0f * 255.0f );
			styleScale[ style ][ channel ] = float( value ) / 255.0f;
		}
	}
	staged.cellCount = cells;
	layout			 = staged;
	palette			 = source;
	indices			 = bsp.LumpData( LUMP_LIGHT_ARRAY );
	paletteCount	 = records;
	error			 = SOURCE_GRID_OK;
	return true;
}

bool sourceGridView_t::ReadCell( int index, sourceGridCell_t &out ) const {
	out = sourceGridCell_t( );
	if ( palette == NULL || index < 0 || index >= layout.cellCount ) {
		return false;
	}
	const unsigned char *entry	= indices + index * 2;
	const int			 record = int( entry[ 0 ] ) | int( entry[ 1 ] ) << 8;
	if ( record >= paletteCount ) {
		return false;
	}
	const unsigned char *data = palette + record * GRID_RECORD_BYTES;
	memcpy( out.ambient, data, sizeof( out.ambient ) );
	memcpy( out.direct, data + 12, sizeof( out.direct ) );
	memcpy( out.styles, data + 24, sizeof( out.styles ) );
	memcpy( out.latLong, data + 28, sizeof( out.latLong ) );
	return true;
}

void sourceGridCell_t::Direction( double direction[ 3 ] ) const {
	// Raven's direction uses a four-step byte index into a 1024-sample inclusive sine table.
	const double step	   = 4 * 6.28318530717958647692 / 1023;
	const double latitude  = latLong[ 1 ] * step;
	const double longitude = latLong[ 0 ] * step;
	direction[ 0 ]		   = cos( latitude ) * sin( longitude );
	direction[ 1 ]		   = sin( latitude ) * sin( longitude );
	direction[ 2 ]		   = cos( longitude );
}

bool sourceGridView_t::Sample( const double point[ 3 ], sourceGridSample_t &out ) const {
	out = sourceGridSample_t( );
	if ( palette == NULL || point == NULL ) {
		return false;
	}
	int	   base[ 3 ];
	double fraction[ 3 ];
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( !( point[ axis ] >= -DBL_MAX && point[ axis ] <= DBL_MAX ) ) {
			return false;
		}
		const double local	 = ( point[ axis ] - layout.origin[ axis ] ) / layout.spacing[ axis ];
		const double clamped = fmax( 0, fmin( local, layout.dimensions[ axis ] - 1 ) );
		base[ axis ]		 = int( clamped );
		fraction[ axis ]	 = clamped - base[ axis ];
	}
	sourceGridSample_t result;
	for ( int corner = 0; corner < 8; ++corner ) {
		double weight = 1;
		int	   cell[ 3 ];
		for ( int axis = 0; axis < 3; ++axis ) {
			const bool high = ( corner & ( 1 << axis ) ) != 0;
			cell[ axis ]	= base[ axis ] + ( high ? 1 : 0 );
			weight *= high ? fraction[ axis ] : 1 - fraction[ axis ];
		}
		if ( weight <= 0 ) {
			continue;
		}
		const int index = cell[ 0 ] + layout.dimensions[ 0 ] * ( cell[ 1 ] + layout.dimensions[ 1 ] * cell[ 2 ] );
		sourceGridCell_t source;
		if ( !ReadCell( index, source ) ) {
			return false;
		}
		if ( source.styles[ 0 ] == GRID_STYLE_END ) {
			continue;
		}
		result.validWeight += weight;
		for ( int slot = 0; slot < 4 && source.styles[ slot ] != GRID_STYLE_END; ++slot ) {
			for ( int channel = 0; channel < 3; ++channel ) {
				const double scale = styleScale[ source.styles[ slot ] ][ channel ] * weight / 255;
				result.ambient[ channel ] += source.ambient[ slot ][ channel ] * scale;
				result.direct[ channel ] += source.direct[ slot ][ channel ] * scale;
			}
		}
		double direction[ 3 ];
		source.Direction( direction );
		for ( int axis = 0; axis < 3; ++axis ) {
			result.direction[ axis ] += weight * direction[ axis ];
		}
	}
	if ( result.validWeight > 0 ) {
		double lengthSquared = 0;
		for ( int channel = 0; channel < 3; ++channel ) {
			result.ambient[ channel ] /= result.validWeight;
			result.direct[ channel ] /= result.validWeight;
			lengthSquared += result.direction[ channel ] * result.direction[ channel ];
		}
		if ( lengthSquared > 1e-12 ) {
			const double length = sqrt( lengthSquared );
			for ( int axis = 0; axis < 3; ++axis ) {
				result.direction[ axis ] /= length;
			}
		}
	}
	out = result;
	return true;
}

} // namespace q3converter
