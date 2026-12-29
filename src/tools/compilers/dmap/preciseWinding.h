#pragma once

// A small error in the world-sized starting polygon becomes a wide gap
// where shallow slopes meet. Round only after clipping the entire face.
struct brushPoint_t {
	double xyz[ 3 ];

	double Distance( const idPlane &plane ) const {
		return xyz[ 0 ] * plane[ 0 ] + xyz[ 1 ] * plane[ 1 ] + xyz[ 2 ] * plane[ 2 ] + plane[ 3 ];
	}
};

static void BaseBrushFace( const idPlane &plane, idList<brushPoint_t> &points ) {
	// Solve for the dominant coordinate to avoid division by a small normal
	// component. The other axes span the full legal map extent.
	int axis = 0;
	for ( int i = 1; i < 3; ++i ) {
		if ( idMath::Fabs( plane[ i ] ) > idMath::Fabs( plane[ axis ] ) ) {
			axis = i;
		}
	}
	points.SetNum( 0, false );
	if ( plane[ axis ] == 0.0f ) {
		return;
	}
	const int	 u		= ( axis + 1 ) % 3;
	const int	 v		= ( axis + 2 ) % 3;
	const double extent = plane[ axis ] > 0.0f ? MAX_WORLD_SIZE : -MAX_WORLD_SIZE;
	for ( int i = 0; i < 4; ++i ) {
		brushPoint_t point = { };
		point.xyz[ u ]	   = i < 2 ? MAX_WORLD_SIZE : -MAX_WORLD_SIZE;
		point.xyz[ v ]	   = ( i == 0 || i == 3 ) ? extent : -extent;
		point.xyz[ axis ]  = -point.Distance( plane ) / plane[ axis ];
		points.Append( point );
	}
}

static void ClipBrushFace( const idPlane &plane, idList<brushPoint_t> &points, idList<brushPoint_t> &output ) {
	output.SetNum( 0, false );
	bool inside = false;
	for ( int i = 0; i < points.Num( ); ++i ) {
		const brushPoint_t &a  = points[ i ];
		const brushPoint_t &b  = points[ ( i + 1 ) % points.Num( ) ];
		const double		da = a.Distance( plane );
		const double		db = b.Distance( plane );
		if ( da <= 0.0 ) {
			output.Append( a );
			inside |= da < 0.0;
		}
		if ( ( da < 0.0 && db > 0.0 ) || ( da > 0.0 && db < 0.0 ) ) {
			const double fraction = da / ( da - db );
			brushPoint_t mid;
			for ( int j = 0; j < 3; ++j ) {
				mid.xyz[ j ] = a.xyz[ j ] + fraction * ( b.xyz[ j ] - a.xyz[ j ] );
			}
			const int type = plane.Type( );
			if ( type < PLANETYPE_TRUEAXIAL ) {
				const int axis	= type % 3;
				mid.xyz[ axis ] = double( plane.Dist( ) ) / plane[ axis ];
			}
			output.Append( mid );
		}
	}
	if ( !inside || output.Num( ) < 3 ) {
		output.SetNum( 0, false );
	}
	points.Swap( output );
}

static idWinding *FinishClippedFace( const idList<brushPoint_t> &points ) {
	if ( points.Num() < 3 ) {
		return NULL;
	}
	idWinding *w = new idWinding( points.Num() );
	w->SetNumPoints( points.Num() );
	for ( int i = 0; i < points.Num(); ++i ) {
		const double *xyz = points[i].xyz;
		(*w)[i] = idVec5( float( xyz[0] ), float( xyz[1] ), float( xyz[2] ), 0.0f, 0.0f );
	}
	return w;
}
