// Copyright (C) 2026 JKX
// Classic Q3 texgen discards one world axis. Its vertices can be snapped off
// the mathematical brush plane, so fit in those original coordinates first.
struct axialBrushVertex_t {
	idVec3 xyz;
	idVec2 st;
};

static bool FitAxialBrushUV( const axialBrushVertex_t *v, int count, const bool *corner, int x, int y,
							 double gradient[ 2 ][ 2 ], double origin[ 4 ] ) {
	int used = 0;
	for ( int i = 0; i < count; ++i ) {
		if ( corner[ i ] ) {
			++used;
			origin[ 0 ] += v[ i ].xyz[ x ];
			origin[ 1 ] += v[ i ].xyz[ y ];
			origin[ 2 ] += v[ i ].st.x;
			origin[ 3 ] += v[ i ].st.y;
		}
	}
	if ( used < 3 ) {
		return false;
	}
	for ( int j = 0; j < 4; ++j ) {
		origin[ j ] /= used;
	}
	double xx			 = 0;
	double yy			 = 0;
	double xy			 = 0;
	double rhs[ 2 ][ 2 ] = { };
	for ( int i = 0; i < count; ++i ) {
		if ( !corner[ i ] ) {
			continue;
		}
		const double dx = v[ i ].xyz[ x ] - origin[ 0 ];
		const double dy = v[ i ].xyz[ y ] - origin[ 1 ];
		xx += dx * dx;
		yy += dy * dy;
		xy += dx * dy;
		for ( int c = 0; c < 2; ++c ) {
			const double st = v[ i ].st[ c ] - origin[ 2 + c ];
			rhs[ c ][ 0 ] += dx * st;
			rhs[ c ][ 1 ] += dy * st;
		}
	}
	const double determinant = xx * yy - xy * xy;
	if ( determinant <= xx * yy * 1e-12 ) {
		return false;
	}
	for ( int c = 0; c < 2; ++c ) {
		gradient[ c ][ 0 ] = ( rhs[ c ][ 0 ] * yy - rhs[ c ][ 1 ] * xy ) / determinant;
		gradient[ c ][ 1 ] = ( rhs[ c ][ 1 ] * xx - rhs[ c ][ 0 ] * xy ) / determinant;
	}
	return true;
}

// q3map/tjunction.c interpolates texture coordinates along the original edge.
static bool BrushEdgeFraction( const axialBrushVertex_t &a, const axialBrushVertex_t &b, const axialBrushVertex_t &p,
							   float &fraction ) {
	const idVec3 edge		   = b.xyz - a.xyz;
	const float	 lengthSquared = edge.LengthSqr( );
	if ( lengthSquared == 0 ) {
		return false;
	}
	fraction = ( ( p.xyz - a.xyz ) * edge ) / lengthSquared;
	return fraction > 0 && fraction < 1 && ( p.xyz - a.xyz - fraction * edge ).LengthSqr( ) <= 0.25f * 0.25f &&
		   ( a.st + fraction * ( b.st - a.st ) ).Compare( p.st, 0.001f );
}

static const int MAX_BRUSH_UV_VERTICES = 256;

static bool BrushRingCorners( const bspView_t &bsp, const bspSurface_t &surface, const axialBrushVertex_t *v,
							  bool *corner, int &ring ) {
	const int count = surface.vertexCount;
	bool	  fan	= surface.indexCount == 3 * ( count - 1 );
	ring			= fan ? count - 1 : count;
	if ( ring < 3 || ( !fan && surface.indexCount != 3 * ( count - 2 ) ) ) {
		return false;
	}
	int perimeter[ MAX_BRUSH_UV_VERTICES ] = { };
	for ( int i = 0; i < surface.indexCount; i += 3 ) {
		int	 tri[ 3 ];
		bool hasCenter = false;
		for ( int j = 0; j < 3; ++j ) {
			if ( !bsp.ReadIndex( surface.firstIndex + i + j, tri[ j ] ) || tri[ j ] < 0 || tri[ j ] >= count ) {
				return false;
			}
			hasCenter |= tri[ j ] == ring;
		}
		if ( fan && !hasCenter ) {
			return false;
		}
		for ( int j = 0; j < 3; ++j ) {
			const int a = tri[ j ];
			const int b = tri[ ( j + 1 ) % 3 ];
			if ( a == b ) {
				return false;
			}
			if ( a < ring && b < ring ) {
				if ( ( a + 1 ) % ring == b ) {
					++perimeter[ a ];
				} else if ( ( b + 1 ) % ring == a ) {
					++perimeter[ b ];
				}
			}
		}
	}
	idVec3 center = vec3_origin;
	idVec2 centerUV( 0, 0 );
	for ( int i = 0; i < ring; ++i ) {
		if ( perimeter[ i ] != 1 ) {
			return false;
		}
		center += v[ i ].xyz;
		centerUV += v[ i ].st;
	}
	if ( fan ) {
		if ( !( center / float( ring ) ).Compare( v[ ring ].xyz, 0.001f ) ||
			 !( centerUV / float( ring ) ).Compare( v[ ring ].st, 0.001f ) ) {
			return false;
		}
		corner[ ring ] = false;
	}
	int left = ring;
	int prev = ring - 1;
	for ( int i = 0; i < ring && left > 3; ++i ) {
		const int next = ( i + 1 ) % ring;
		float	  fraction;
		if ( BrushEdgeFraction( v[ prev ], v[ next ], v[ i ], fraction ) ) {
			corner[ i ] = false;
			--left;
		} else {
			prev = i;
		}
	}
	return left < ring || fan;
}

// RBSP triangle order need not follow the perimeter. Recover a snapped
// T-junction only when the two boundary edges lead to on-plane endpoints
// and the source ST agrees with interpolation. Never move a brush plane.
static bool BoundaryNeighbours( const bspView_t &bsp, const bspSurface_t &surface, int index, int ends[ 2 ],
								const mapSettings_t &settings, mapReport_t &report ) {
	const uint64_t work = uint64_t( surface.indexCount ) + surface.vertexCount;
	if ( work > settings.geometry.limits.maximumReferences - report.references ) {
		report.error		  = MAP_GEOMETRY_ERROR;
		report.geometry.error = GEOMETRY_WORK_LIMIT;
		return false;
	}
	report.references += work;
	int edges[ MAX_BRUSH_UV_VERTICES ] = { };
	for ( int i = 0; i + 2 < surface.indexCount; i += 3 ) {
		int tri[ 3 ];
		for ( int j = 0; j < 3; ++j ) {
			if ( !bsp.ReadIndex( surface.firstIndex + i + j, tri[ j ] ) || tri[ j ] < 0 ||
				 tri[ j ] >= surface.vertexCount ) {
				return false;
			}
		}
		for ( int j = 0; j < 3; ++j ) {
			if ( tri[ j ] == index ) {
				++edges[ tri[ ( j + 1 ) % 3 ] ];
				++edges[ tri[ ( j + 2 ) % 3 ] ];
			}
		}
	}
	int count = 0;
	for ( int i = 0; i < surface.vertexCount; ++i ) {
		if ( edges[ i ] > 2 ) {
			return false;
		}
		if ( edges[ i ] == 1 ) {
			if ( count == 2 ) {
				return false;
			}
			ends[ count++ ] = i;
		}
	}
	return count == 2;
}

static bool RecoverBrushEdge( const bspView_t &bsp, const bspSurface_t &surface, axialBrushVertex_t *v,
							  const bool *onPlane, int index, const idVec3 &normal, float distance,
							  const mapSettings_t &settings, mapReport_t &report ) {
	int ends[ 2 ];
	if ( !BoundaryNeighbours( bsp, surface, index, ends, settings, report ) )
		return false;
	// Several consecutive junctions may have been welded to the same
	// neighbouring edge. Follow the perimeter, never an interior diagonal.
	for ( int i = 0; i < 2; ++i ) {
		int previous = index;
		for ( int steps = 0; !onPlane[ ends[ i ] ]; ++steps ) {
			int next[ 2 ];
			if ( steps >= surface.vertexCount || ends[ i ] == index ||
				 !BoundaryNeighbours( bsp, surface, ends[ i ], next, settings, report ) )
				return false;
			const int forward = next[ 0 ] == previous ? 1 : 0;
			if ( next[ 1 - forward ] != previous )
				return false;
			previous  = ends[ i ];
			ends[ i ] = next[ forward ];
		}
	}
	float			   fraction;
	axialBrushVertex_t sample = v[ index ];
	sample.xyz -= normal * ( normal * sample.xyz - distance );
	if ( !BrushEdgeFraction( v[ ends[ 0 ] ], v[ ends[ 1 ] ], sample, fraction ) )
		return false;
	v[ index ].xyz.Lerp( v[ ends[ 0 ] ].xyz, v[ ends[ 1 ] ].xyz, fraction );
	return true;
}

static bool AxialBrushTextureMatrix( const bspView_t &bsp, const collisionSide_t &side, const bspSurface_t &surface,
									 const idVec4 axes[ 2 ], const idVec3 &normal, float matrix[ 2 ][ 3 ],
									 float planeTolerance, const mapSettings_t &settings, mapReport_t &report ) {
	const int count = surface.vertexCount;
	if ( count < 3 || count > MAX_BRUSH_UV_VERTICES ) {
		return false;
	}
	const uint64_t work = surface.indexCount + uint64_t( count ) * 16;
	if ( work > settings.geometry.limits.maximumReferences - report.references ) {
		report.error		  = MAP_GEOMETRY_ERROR;
		report.geometry.error = GEOMETRY_WORK_LIMIT;
		return false;
	}
	report.references += work;
	axialBrushVertex_t v[ MAX_BRUSH_UV_VERTICES ];
	bool			   corner[ MAX_BRUSH_UV_VERTICES ];
	bool onPlane[ MAX_BRUSH_UV_VERTICES ];
	int				   drop = 2;
	for ( int i = 0; i < 2; ++i ) {
		if ( idMath::Fabs( normal[ i ] ) > idMath::Fabs( normal[ drop ] ) ) {
			drop = i;
		}
	}
	const int x			= ( drop + 1 ) % 3;
	const int y			= ( drop + 2 ) % 3;
	int		  supported = 0;
	bool	  aligned	= true;
	for ( int i = 0; i < count; ++i ) {
		bspVertex_t vertex;
		if ( !bsp.ReadVertex( surface.firstVertex + i, vertex ) ) {
			return false;
		}
		v[ i ].xyz.Set( vertex.xyz[ 0 ], vertex.xyz[ 1 ], vertex.xyz[ 2 ] );
		v[ i ].st.Set( vertex.st[ 0 ], vertex.st[ 1 ] );
		const float offset = idMath::Fabs( normal * v[ i ].xyz - side.plane.distance );
		onPlane[ i ]	   = offset <= planeTolerance;
		supported += onPlane[ i ];
		aligned &= normal * idVec3( vertex.normal[ 0 ], vertex.normal[ 1 ], vertex.normal[ 2 ] ) >= 0.99999f;
		if ( !onPlane[ i ] && ( surface.type != MST_PLANAR || side.source.surface <= 0 ||
								surface.shader != side.source.shader || offset > 0.5f ) ) {
			return false;
		}
		corner[ i ] = true;
	}
	for ( int i = 0; i < count; ++i ) {
		if ( onPlane[ i ] ||
			 RecoverBrushEdge( bsp, surface, v, onPlane, i, normal, side.plane.distance, settings, report ) ) {
			continue;
		}
		// Raven can weld a corner shared by multiple faces, not just a
		// T-junction. Its original axial ST survives. Require a direct
		// link, matching normals and independent support on the plane.
		// The fit below must still reproduce every vertex's texture UV.
		bspSurface_t linked;
		if ( report.error != MAP_OK || !aligned || supported < 2 || !bsp.ReadSurface( side.source.surface, linked ) ||
			 linked.firstVertex != surface.firstVertex || linked.firstIndex != surface.firstIndex ) {
			return false;
		}
	}
	int ring = count;
	for ( int attempt = 0; attempt < 2; ++attempt ) {
		if ( attempt && !BrushRingCorners( bsp, surface, v, corner, ring ) ) {
			return false;
		}
		double g[ 2 ][ 2 ];
		double origin[ 4 ] = { };
		if ( !FitAxialBrushUV( v, count, corner, x, y, g, origin ) ) {
			return false;
		}
		idVec2 uv[ MAX_BRUSH_UV_VERTICES ];
		int	   first = -1;
		for ( int i = 0; i < ring; ++i ) {
			if ( corner[ i ] ) {
				first = i;
				for ( int c = 0; c < 2; ++c ) {
					uv[ i ][ c ] = float( origin[ c + 2 ] + g[ c ][ 0 ] * ( v[ i ].xyz[ x ] - origin[ 0 ] ) +
										  g[ c ][ 1 ] * ( v[ i ].xyz[ y ] - origin[ 1 ] ) );
				}
			}
		}
		bool valid = true;
		int	 a	   = first;
		do {
			int b = ( a + 1 ) % ring;
			while ( !corner[ b ] ) {
				b = ( b + 1 ) % ring;
			}
			for ( int i = ( a + 1 ) % ring; i != b; i = ( i + 1 ) % ring ) {
				float fraction;
				if ( !BrushEdgeFraction( v[ a ], v[ b ], v[ i ], fraction ) ) {
					return false;
				}
				uv[ i ] = uv[ a ] + fraction * ( uv[ b ] - uv[ a ] );
			}
			a = b;
		} while ( a != first );
		idVec2 sum( 0, 0 );
		for ( int i = 0; i < ring; ++i ) {
			sum += uv[ i ];
			valid &= uv[ i ].Compare( v[ i ].st, 0.001f );
		}
		if ( ring != count ) {
			valid &= ( sum / float( ring ) ).Compare( v[ ring ].st, 0.001f );
		}
		if ( valid ) {
			for ( int c = 0; c < 2; ++c ) {
				idVec3 gradient	 = vec3_origin;
				gradient[ x ]	 = float( g[ c ][ 0 ] );
				gradient[ y ]	 = float( g[ c ][ 1 ] );
				matrix[ c ][ 0 ] = gradient * axes[ 0 ].ToVec3( );
				matrix[ c ][ 1 ] = gradient * axes[ 1 ].ToVec3( );
				matrix[ c ][ 2 ] = float( origin[ 2 + c ] - g[ c ][ 0 ] * origin[ 0 ] - g[ c ][ 1 ] * origin[ 1 ] +
										  ( gradient * normal ) * side.plane.distance / normal.LengthSqr( ) );
			}
			return true;
		}
	}
	return false;
}

static axialBrushVertex_t TerrainVertex( const bspVertex_t &v ) {
	return { idVec3( v.xyz[ 0 ], v.xyz[ 1 ], v.xyz[ 2 ] ), idVec2( v.st[ 0 ], v.st[ 1 ] ) };
}

// A snapped T-junction can split one terrain face into a large triangle
// and a thin wedge. Recover the original corner across their shared edge
// only when the inserted vertex interpolates both position and texture.
static bool RecoverTerrainCorner( const bspView_t &bsp, const bspSurface_t &surface, const idVec3 &normal,
								  float distance, float tolerance, const int indices[ 3 ], bspVertex_t points[ 3 ],
								  int split, bool blend, const mapSettings_t &settings, mapReport_t &report ) {
	const axialBrushVertex_t inserted = TerrainVertex( points[ split ] );
	if ( idMath::Fabs( normal * inserted.xyz - distance ) > 0.25f ) {
		return false;
	}
	if ( uint64_t( surface.indexCount ) > settings.geometry.limits.maximumReferences - report.references ) {
		report.error		  = MAP_GEOMETRY_ERROR;
		report.geometry.error = GEOMETRY_WORK_LIMIT;
		return false;
	}
	report.references += surface.indexCount;
	for ( int i = 0; i + 2 < surface.indexCount; i += 3 ) {
		int tri[ 3 ];
		for ( int j = 0; j < 3; ++j ) {
			if ( !bsp.ReadIndex( surface.firstIndex + i + j, tri[ j ] ) || tri[ j ] < 0 ||
				 tri[ j ] >= surface.vertexCount ) {
				return false;
			}
		}
		for ( int j = 0; j < 3; ++j ) {
			if ( tri[ j ] != indices[ split ] ) {
				continue;
			}
			for ( int step = 1; step <= 2; ++step ) {
				if ( tri[ ( j + 3 - step ) % 3 ] != indices[ ( split + step ) % 3 ] ) {
					continue;
				}
				const int	opposite = ( split + 3 - step ) % 3;
				bspVertex_t endpoint;
				if ( !bsp.ReadVertex( surface.firstVertex + tri[ ( j + step ) % 3 ], endpoint ) ) {
					return false;
				}
				const axialBrushVertex_t corner = TerrainVertex( endpoint );
				float					 fraction;
				if ( idMath::Fabs( normal * corner.xyz - distance ) > tolerance ||
					 !BrushEdgeFraction( corner, TerrainVertex( points[ opposite ] ), inserted, fraction ) ) {
					continue;
				}
				const idVec3 a		= TerrainVertex( points[ ( split + 2 ) % 3 ] ).xyz - corner.xyz;
				const idVec3 b		= TerrainVertex( points[ ( split + 1 ) % 3 ] ).xyz - corner.xyz;
				const idVec3 face	= a.Cross( b );
				const float	 facing = face * normal;
				if ( facing <= 0 || facing * facing * 1.01f < face.LengthSqr( ) ) {
					continue;
				}
				if ( blend ) {
					const float alpha = endpoint.color[ 0 ][ 3 ];
					if ( idMath::Fabs( alpha + fraction * ( points[ opposite ].color[ 0 ][ 3 ] - alpha ) -
									   points[ split ].color[ 0 ][ 3 ] ) > 1.0f ) {
						continue;
					}
				}
				points[ split ] = endpoint;
				return true;
			}
		}
	}
	return false;
}

// Recover the brushDef3 affine texture projection from the linked draw surface.
// Use the map reader's own tangent basis, including its convention at axial poles.
static bool BrushTextureMatrix( const bspView_t &bsp, const collisionSide_t &side, const bspSurface_t &surface,
								float matrix[ 2 ][ 3 ], const mapSettings_t &settings, mapReport_t &report,
								const collisionHull_t *terrain = NULL, float *blendPlane = NULL, bool welded = false ) {
	idVec3		   rows[ 2 ];
	const idVec3   normal( side.plane.normal[ 0 ], side.plane.normal[ 1 ], side.plane.normal[ 2 ] );
	idMapBrushSide basis;
	basis.SetPlane( idPlane( normal, side.plane.distance ) );
	const idVec3 identity[ 2 ] = { idVec3( 1, 0, 0 ), idVec3( 0, 1, 0 ) };
	basis.SetTextureMatrix( identity );
	idVec4 axes[ 2 ];
	basis.GetTextureVectors( axes );
	const uint64_t work = uint64_t( surface.indexCount ) + surface.vertexCount;
	if ( work > settings.geometry.limits.maximumReferences - report.references ) {
		report.error		  = MAP_GEOMETRY_ERROR;
		report.geometry.error = GEOMETRY_WORK_LIMIT;
		return false;
	}
	report.references += work;
	// Phong terrain batches many independent brush planes into one indexed surface.
	const float planeTolerance =
		( idMath::Fabs( normal.x ) + idMath::Fabs( normal.y ) + idMath::Fabs( normal.z ) ) / 16.0f + 0.0005f;
	float largest = 0;
	for ( int i = 0; i + 2 < surface.indexCount; i += 3 ) {
		if ( settings.geometry.limits.cancelled != NULL &&
			 settings.geometry.limits.cancelled( settings.geometry.limits.context ) ) {
			report.error		  = MAP_GEOMETRY_ERROR;
			report.geometry.error = GEOMETRY_CANCELLED;
			return false;
		}
		idVec2		xy[ 3 ];
		bspVertex_t points[ 3 ];
		int			indices[ 3 ];
		for ( int j = 0; j < 3; ++j ) {
			int &index = indices[ j ];
			if ( !bsp.ReadIndex( surface.firstIndex + i + j, index ) ||
				 !bsp.ReadVertex( surface.firstVertex + index, points[ j ] ) ) {
				return false;
			}
			const idVec3 position( points[ j ].xyz[ 0 ], points[ j ].xyz[ 1 ], points[ j ].xyz[ 2 ] );
			xy[ j ].Set( axes[ 0 ].ToVec3( ) * position, axes[ 1 ].ToVec3( ) * position );
		}
		float coverage = 0.0f;
		// Prefer a normal grid fit. On directly linked draws only, Raven
		// can weld a corner beyond the grid rounding error. Require an
		// anchored vertex and the original winding to face this side.
		if ( welded ) {
			const idVec3 a		= TerrainVertex( points[ 0 ] ).xyz;
			const idVec3 b		= TerrainVertex( points[ 1 ] ).xyz;
			const idVec3 c		= TerrainVertex( points[ 2 ] ).xyz;
			const idVec3 cross	= ( c - a ).Cross( b - a );
			const float	 facing = cross * normal;
			if ( facing <= 0 || facing * facing < 0.999f * 0.999f * cross.LengthSqr( ) )
				continue;
			bool  anchored = false;
			float furthest = 0;
			for ( int j = 0; j < 3; ++j ) {
				const float offset = idMath::Fabs( normal * TerrainVertex( points[ j ] ).xyz - side.plane.distance );
				anchored |= offset <= planeTolerance;
				furthest = Max( furthest, offset );
			}
			if ( !anchored || furthest > 0.25f )
				continue;
		}
		if ( terrain != NULL && surface.type == MST_PLANAR ) {
			// RBSP batches coplanar faces with separate UV islands. Only the
			// portion inside this source hull can establish this side's basis.
			if ( uint64_t( terrain->sides.Num( ) ) > settings.geometry.limits.maximumReferences - report.references ) {
				report.error		  = MAP_GEOMETRY_ERROR;
				report.geometry.error = GEOMETRY_WORK_LIMIT;
				return false;
			}
			report.references += terrain->sides.Num( );
			idWinding footprint;
			for ( int j = 0; j < 3; ++j ) {
				const idVec3 point( points[ j ].xyz[ 0 ], points[ j ].xyz[ 1 ], points[ j ].xyz[ 2 ] );
				if ( !welded && idMath::Fabs( normal * point - side.plane.distance ) > planeTolerance ) {
					break;
				}
				footprint.AddPoint( point );
			}
			if ( footprint.GetNumPoints( ) != 3 ) {
				continue;
			}
			// Phong normals can point behind an adjacent cliff face. Use
			// the Raven triangle winding to decide facing, as for terrain soup.
			const idVec3 a = footprint[ 2 ].ToVec3( ) - footprint[ 0 ].ToVec3( );
			const idVec3 b = footprint[ 1 ].ToVec3( ) - footprint[ 0 ].ToVec3( );
			if ( a.Cross( b ) * normal <= 0 ) {
				continue;
			}
			for ( int j = 0; j < terrain->sides.Num( ); ++j ) {
				const bspPlane_t &bound = terrain->sides[ j ].plane;
				const idVec3	  outward( bound.normal[ 0 ], bound.normal[ 1 ], bound.normal[ 2 ] );
				if ( !terrain->sides[ j ].compilerBevel && &terrain->sides[ j ] != &side &&
					 !footprint.ClipInPlace( idPlane( -outward, -bound.distance ), 0.0f ) ) {
					break;
				}
			}
			if ( footprint.GetNumPoints( ) < 3 ) {
				continue;
			}
			coverage = footprint.GetArea( );
			if ( coverage <= largest ) {
				continue;
			}
		} else if ( terrain != NULL ) {
			idVec3 center  = vec3_origin;
			int	   onPlane = 0;
			int	   split   = -1;
			for ( int j = 0; j < 3; ++j ) {
				const idVec3 point( points[ j ].xyz[ 0 ], points[ j ].xyz[ 1 ], points[ j ].xyz[ 2 ] );
				if ( idMath::Fabs( normal * point - side.plane.distance ) <= planeTolerance ) {
					++onPlane;
				} else {
					split = j;
				}
				center += point;
			}
			center /= 3.0f;
			// A welded corner may drift off the original plane. Require a matching
			// edge and the triangle centroid on the side, not just a shared edge.
			if ( !welded && onPlane < 2 ) {
				continue;
			}
			if ( !welded && idMath::Fabs( normal * center - side.plane.distance ) > planeTolerance ) {
				if ( split < 0 || !side.source.surface || surface.type != MST_TRIANGLE_SOUP ||
					 !RecoverTerrainCorner( bsp, surface, normal, side.plane.distance, planeTolerance, indices, points,
											split, blendPlane != NULL, settings, report ) ) {
					if ( report.error != MAP_OK ) {
						return false;
					}
					continue;
				}
				const idVec3 corner = TerrainVertex( points[ split ] ).xyz;
				xy[ split ].Set( axes[ 0 ].ToVec3( ) * corner, axes[ 1 ].ToVec3( ) * corner );
				center = ( corner + TerrainVertex( points[ ( split + 1 ) % 3 ] ).xyz +
						   TerrainVertex( points[ ( split + 2 ) % 3 ] ).xyz ) /
						 3.0f;
			}
			bool matches = true;
			if ( uint64_t( terrain->sides.Num( ) ) > settings.geometry.limits.maximumReferences - report.references ) {
				report.error		  = MAP_GEOMETRY_ERROR;
				report.geometry.error = GEOMETRY_WORK_LIMIT;
				return false;
			}
			report.references += terrain->sides.Num( );
			for ( int j = 0; j < terrain->sides.Num( ); ++j ) {
				const bspPlane_t &bound = terrain->sides[ j ].plane;
				const idVec3	  outward( bound.normal[ 0 ], bound.normal[ 1 ], bound.normal[ 2 ] );
				// Raven's swept-box bevels are absent from the editable
				// hull and can cut across its authored render triangles.
				if ( !terrain->sides[ j ].compilerBevel && !( welded && &terrain->sides[ j ] == &side ) &&
					 outward * center - bound.distance > planeTolerance ) {
					matches = false;
					break;
				}
			}
			if ( !matches ) {
				continue;
			}
		}
		idMat2		edges( xy[ 1 ] - xy[ 0 ], xy[ 2 ] - xy[ 0 ] );
		const float area = coverage > 0.0f ? coverage : idMath::Fabs( edges.Determinant( ) );
		if ( area <= largest || !edges.InverseSelf( ) ) {
			continue;
		}
		largest = area;
		if ( blendPlane ) {
			// Project the same triangle and basis used for the side's ST matrix.
			const float	 base = points[ 0 ].color[ 0 ][ 3 ];
			const idVec2 gradient =
				edges * idVec2( points[ 1 ].color[ 0 ][ 3 ] - base, points[ 2 ].color[ 0 ][ 3 ] - base );
			const idVec3 direction = axes[ 0 ].ToVec3( ) * gradient.x + axes[ 1 ].ToVec3( ) * gradient.y;
			memcpy( blendPlane, direction.ToFloatPtr( ), 3 * sizeof( float ) );
			blendPlane[ 3 ] = base - gradient * xy[ 0 ];
		}
		for ( int channel = 0; channel < 2; ++channel ) {
			const float	 base = points[ 0 ].st[ channel ];
			const idVec2 gradient =
				edges * idVec2( points[ 1 ].st[ channel ] - base, points[ 2 ].st[ channel ] - base );
			rows[ channel ].Set( gradient.x, gradient.y, base - gradient * xy[ 0 ] );
		}
	}
	if ( largest == 0 ) {
		if ( terrain && !welded && side.source.surface > 0 && report.error == MAP_OK ) {
			return BrushTextureMatrix( bsp, side, surface, matrix, settings, report, terrain, blendPlane, true );
		}
		return false;
	}
	// Only planar draw surfaces share one UV basis across the whole vertex array.
	for ( int i = 0; terrain == NULL && i < surface.vertexCount; ++i ) {
		bspVertex_t vertex;
		if ( !bsp.ReadVertex( surface.firstVertex + i, vertex ) ) {
			return false;
		}
		const idVec3 position( vertex.xyz[ 0 ], vertex.xyz[ 1 ], vertex.xyz[ 2 ] );
		if ( idMath::Fabs( normal * position - side.plane.distance ) > planeTolerance ) {
			return AxialBrushTextureMatrix( bsp, side, surface, axes, normal, matrix, planeTolerance, settings,
											report );
		}
		const idVec3 xy( axes[ 0 ].ToVec3( ) * position, axes[ 1 ].ToVec3( ) * position, 1 );
		for ( int channel = 0; channel < 2; ++channel ) {
			if ( idMath::Fabs( rows[ channel ] * xy - vertex.st[ channel ] ) > 0.001f ) {
				return AxialBrushTextureMatrix( bsp, side, surface, axes, normal, matrix, planeTolerance, settings,
												report );
			}
		}
	}
	for ( int i = 0; i < 2; ++i ) {
		for ( int j = 0; j < 3; ++j ) {
			matrix[ i ][ j ] = rows[ i ][ j ];
		}
	}
	return true;
}

// Brush planes in brushDef3 are model-local. Q4 adds the entity origin to
// its texture vectors on parse, so remove that offset from the stored shift.
static bool EntityTextureMatrix( const bspView_t &bsp, const collisionSide_t &side, const bspSurface_t &surface,
								 const float *origin, float matrix[ 2 ][ 3 ], const mapSettings_t &settings,
								 mapReport_t &report ) {
	if ( !BrushTextureMatrix( bsp, side, surface, matrix, settings, report ) ) {
		return false;
	}
	if ( origin != NULL ) {
		idMapBrushSide basis;
		basis.SetPlane( idPlane( idVec3( side.plane.normal[ 0 ], side.plane.normal[ 1 ], side.plane.normal[ 2 ] ),
								 -side.plane.distance ) );
		const idVec3 rows[ 2 ] = { idVec3( matrix[ 0 ][ 0 ], matrix[ 0 ][ 1 ], matrix[ 0 ][ 2 ] ),
								   idVec3( matrix[ 1 ][ 0 ], matrix[ 1 ][ 1 ], matrix[ 1 ][ 2 ] ) };
		basis.SetTextureMatrix( rows );
		idVec4 vectors[ 2 ];
		basis.GetTextureVectors( vectors );
		for ( int i = 0; i < 2; ++i ) {
			matrix[ i ][ 2 ] -= vectors[ i ].ToVec3( ) * idVec3( origin[ 0 ], origin[ 1 ], origin[ 2 ] );
		}
	}
	return true;
}

// A Raven brush side links to only one draw surface after the face is split.
// Index unlinked planar fragments by shader and test only emitted brush sides.
static bool ChargeBrushWork( uint64_t cost, const mapSettings_t &settings, mapReport_t &report ) {
	if ( cost > settings.geometry.limits.maximumReferences - report.references ) {
		report.error		  = MAP_GEOMETRY_ERROR;
		report.geometry.error = GEOMETRY_WORK_LIMIT;
		return false;
	}
	report.references += cost;
	return true;
}

// BSP planar draw records are convex windings, sometimes with an interior fan
// vertex or collinear T-junctions. Check the indexed area before using the hull.
static bool FragmentWinding( const bspView_t &bsp, const bspSurface_t &surface, const idVec3 &normal,
							 idWinding &winding, const mapSettings_t &settings, mapReport_t &report ) {
	if ( surface.vertexCount < 3 || surface.vertexCount > MAX_BRUSH_UV_VERTICES || surface.indexCount < 3 ||
		 surface.indexCount > 3 * MAX_BRUSH_UV_VERTICES ) {
		return false;
	}
	if ( !ChargeBrushWork( uint64_t( surface.vertexCount ) * surface.vertexCount + surface.indexCount, settings,
						   report ) ) {
		return false;
	}
	idVec3 points[ MAX_BRUSH_UV_VERTICES ];
	for ( int i = 0; i < surface.vertexCount; ++i ) {
		bspVertex_t vertex;
		if ( !bsp.ReadVertex( surface.firstVertex + i, vertex ) ) {
			return false;
		}
		points[ i ].Set( vertex.xyz[ 0 ], vertex.xyz[ 1 ], vertex.xyz[ 2 ] );
	}
	// Seed the convex winding from a nondegenerate indexed triangle; later
	// vertices can include T-junctions or an interior fan center.
	winding.SetNumPoints( surface.vertexCount + 4 );
	winding.SetNumPoints( 0 );
	float area = 0;
	for ( int i = 0; i < surface.indexCount; i += 3 ) {
		int ids[ 3 ];
		for ( int j = 0; j < 3; ++j ) {
			if ( !bsp.ReadIndex( surface.firstIndex + i + j, ids[ j ] ) || ids[ j ] < 0 ||
				 ids[ j ] >= surface.vertexCount ) {
				return false;
			}
		}
		const float tri = idWinding::TriangleArea( points[ ids[ 0 ] ], points[ ids[ 1 ] ], points[ ids[ 2 ] ] );
		if ( tri > 0 && winding.GetNumPoints( ) == 0 ) {
			for ( int j = 0; j < 3; ++j ) {
				winding.AddToConvexHull( points[ ids[ j ] ], normal, 0.00001f );
			}
		}
		area += tri;
	}
	if ( winding.GetNumPoints( ) < 3 ) {
		return false;
	}
	for ( int i = 0; i < surface.vertexCount; ++i ) {
		winding.AddToConvexHull( points[ i ], normal, 0.00001f );
	}
	winding.RemoveColinearPoints( normal, 0.00001f );
	if ( winding.GetNumPoints( ) < 3 || idMath::Fabs( area - winding.GetArea( ) ) > Max( 0.0001f, area * 0.000002f ) ) {
		return false;
	}
	return true;
}

// Require an interval along opposite edges. A single common corner is insufficient.
// The convex hull builder gives both coplanar windings the same orientation.
static bool SharedFragmentEdge( const idWinding &a, const idWinding &b ) {
	const float epsilon = 0.0005f;
	for ( int i = 0; i < a.GetNumPoints( ); ++i ) {
		const idVec3 start	= a[ i ].ToVec3( );
		const idVec3 end	= a[ ( i + 1 ) % a.GetNumPoints( ) ].ToVec3( );
		idVec3		 axis	= end - start;
		const float	 length = axis.Normalize( );
		for ( int j = 0; j < b.GetNumPoints( ); ++j ) {
			// A full shared edge needs no projection. On long diagonals,
			// normalizing and reconstructing the endpoint can exceed the line tolerance.
			if ( length > epsilon && end == b[ j ].ToVec3( ) &&
				 start == b[ ( j + 1 ) % b.GetNumPoints( ) ].ToVec3( ) ) {
				return true;
			}
			const idVec3 x	= b[ j ].ToVec3( ) - start;
			const idVec3 y	= b[ ( j + 1 ) % b.GetNumPoints( ) ].ToVec3( ) - start;
			const float	 hi = x * axis;
			const float	 lo = y * axis;
			if ( Min( length, hi ) - Max( 0.0f, lo ) > epsilon && ( x - axis * hi ).LengthSqr( ) <= epsilon * epsilon &&
				 ( y - axis * lo ).LengthSqr( ) <= epsilon * epsilon ) {
				return true;
			}
		}
	}
	return false;
}

class brushSiblingIndex_t {
	idList<int>			  head;
	idList<int>			  next;
	idList<unsigned char> owners;

	enum {
		LINKED		= 1,
		MULTIPLE	= 2,
		NONBLOCKING = 4
	};

	idList<unsigned char> links;
	idList<bool>		  pane;
	idList<int>			  ownerSide;
	idList<int>			  ownerBrush;
	idList<int>			  depth;
	const siblingUV_t	 *uvModes = NULL;

	struct support_t {
		int brush, plane, next, nextPlane;
	};

	idList<support_t> supports;
	idList<int>		  supportHead;

public:
	int Brush( int source ) const {
		return ownerBrush[ source ];
	}

	int Depth( int source ) const {
		return depth[ source ];
	}

	int Side( int source ) const {
		return ownerSide[ source ];
	}

	bool CanRepeat( int shader ) const {
		return uvModes[ shader ] == SIBLING_UV_REPEAT;
	}

	int First( int shader ) const {
		return head[ shader ];
	}

	bool HasBrushLink( int source ) const {
		return next[ source ] == -2;
	}

	int Next( int source ) const {
		return next[ source ];
	}

	bool WorldDraw( int id ) const {
		return id > 0 && id < links.Num( ) && ( links[ id ] & LINKED );
	}

	bool SharedDraw( int id ) const {
		return id > 0 && id < links.Num( ) &&
			   ( links[ id ] & ( MULTIPLE | NONBLOCKING ) ) == ( MULTIPLE | NONBLOCKING );
	}

	// Raven may batch several brush sides into one planar draw, even when
	// only some of the brushes block movement. A projection on the first
	// solid side cannot claim the render-only portions of the same batch.
	bool IndexWorldDraws( const bspView_t &bsp, const mapSettings_t &settings, const idList<bool> &sprites,
						  uint64_t &work ) {
		bspModel_t world;
		if ( !bsp.ReadModel( 0, world ) )
			return false;
		supportHead.SetNum( sprites.Num( ) );
		for ( int i = 0; i < supportHead.Num( ); ++i )
			supportHead[ i ] = -1;
		supports.SetNum( bsp.RecordCount( LUMP_BRUSH_SIDES ) );
		int count = 0;
		links.SetNum( next.Num( ) );
		for ( int i = 0; i < links.Num( ); ++i )
			links[ i ] = 0;
		for ( int i = 0; i < world.brushCount; ++i ) {
			bspBrush_t	brush;
			bspShader_t material;
			if ( !bsp.ReadBrush( world.firstBrush + i, brush ) || !bsp.ReadShader( brush.shader, material ) ||
				 work < 2u + 2ull * brush.sideCount )
				return false;
			work -= 2u + 2ull * brush.sideCount;
			for ( int j = 0; j < brush.sideCount; ++j ) {
				bspBrushSide_t side;
				if ( !bsp.ReadBrushSide( brush.firstSide + j, side ) )
					return false;
				if ( count >= supports.Num( ) || side.shader < 0 || side.shader >= supportHead.Num( ) )
					return false;
				supports[ count ]		   = { world.firstBrush + i, side.plane, supportHead[ side.shader ], -1 };
				supportHead[ side.shader ] = count++;
				const int id = side.surface;
				if ( id <= 0 || id < world.firstSurface || id >= world.firstSurface + world.surfaceCount ||
					 ( *settings.nativeSurfaces )[ id ] )
					continue;
				bspSurface_t face;
				if ( !bsp.ReadSurface( id, face ) || face.shader < 0 || face.shader >= sprites.Num( ) )
					return false;
				if ( face.shader != side.shader || face.type != MST_PLANAR || face.indexCount < 3 ||
					 !settings.brushMaterials[ face.shader ] || sprites[ face.shader ] ||
					 ( settings.terrainBlends && settings.terrainBlends[ face.shader ] ) )
					continue;
				bspShader_t shader;
				if ( !work || !bsp.ReadShader( face.shader, shader ) )
					return false;
				--work;
				if ( shader.surfaceFlags & ( raven::SURF_NODRAW | raven::SURF_SKY ) ||
					 shader.contents & raven::CONTENTS_FOG )
					continue;
				links[ id ] |= ( links[ id ] & LINKED ) ? MULTIPLE : LINKED;
				if ( NonBlockingWorldBrush( material ) )
					links[ id ] |= NONBLOCKING;
			}
		}
		// A repeated wall material can have thousands of sides on relatively
		// few BSP planes. Group each shader's list by exact plane index so a
		// failed distance test skips every coplanar hull in one step.
		idList<int> first;
		first.SetNum( bsp.RecordCount( LUMP_PLANES ) );
		if ( work < uint64_t( first.Num( ) ) + 2ull * count )
			return false;
		work -= uint64_t( first.Num( ) ) + 2ull * count;
		for ( int i = 0; i < first.Num( ); ++i )
			first[ i ] = -1;
		for ( int shader = 0; shader < supportHead.Num( ); ++shader ) {
			int head = -1;
			for ( int i = supportHead[ shader ]; i != -1; ) {
				support_t &side = supports[ i ];
				const int  next = side.next;
				if ( side.plane < 0 || side.plane >= first.Num( ) )
					return false;
				int &group = first[ side.plane ];
				if ( group == -1 ) {
					side.next = side.nextPlane = head;
					group = head = i;
				} else {
					side.next			   = supports[ group ].next;
					side.nextPlane		   = supports[ group ].nextPlane;
					supports[ group ].next = i;
				}
				i = next;
			}
			supportHead[ shader ] = head;
			for ( int i = head; i != -1; i = supports[ i ].nextPlane )
				first[ supports[ i ].plane ] = -1;
		}
		return true;
	}

	// Flat facets split out of compiled models can have identical vertex
	// normals and ordinary world materials. A material match alone does not
	// supply geometry. Require a plane intersecting the facet and a hull
	// that does not separate it from that side.
	bool CheckSupport( const bspView_t &bsp, const bspSurface_t &face, uint64_t &work, bool &supported ) const {
		supported = true;
		if ( face.vertexCount > MAX_BRUSH_UV_VERTICES || face.vertexCount < 3 )
			return true;
		idVec3 points[ MAX_BRUSH_UV_VERTICES ];
		for ( int j = 0; j < face.vertexCount; ++j ) {
			bspVertex_t v;
			if ( !bsp.ReadVertex( face.firstVertex + j, v ) )
				return false;
			points[ j ].Set( v.xyz[ 0 ], v.xyz[ 1 ], v.xyz[ 2 ] );
		}
		return CheckPoints( bsp, face.shader, points, face.vertexCount, NULL, work, supported );
	}

	// A single RBSP draw can combine an editable wall and the curved
	// spandrels above a doorway. Only retain triangles outside every hull.
	bool SelectFacets( const bspView_t &bsp, int id, const bspSurface_t &face, const brushProjection_t &projection,
					   uint64_t &work, lwoFacetSelection_t &facets ) const {
		const int start = facets.include.Num( );
		if ( face.indexCount % 3 || face.indexCount / 3 > bsp.RecordCount( LUMP_INDICES ) / 3 - start ||
			 work < uint64_t( face.indexCount ) )
			return false;
		work -= face.indexCount;
		int	 kept	  = 0;
		bool hasBrush = false;
		for ( int i = 0; i < face.indexCount; i += 3 ) {
			idVec3 points[ 3 ];
			for ( int j = 0; j < 3; ++j ) {
				int			index;
				bspVertex_t v;
				if ( !bsp.ReadIndex( face.firstIndex + i + j, index ) || index < 0 || index >= face.vertexCount ||
					 !bsp.ReadVertex( face.firstVertex + index, v ) )
					return false;
				points[ j ].Set( v.xyz[ 0 ], v.xyz[ 1 ], v.xyz[ 2 ] );
			}
			// A snapped T-junction can form a long sliver alongside its
			// parent edge. Do not duplicate the edge as an inline decal
			// when the entire facet fits within the 1/8-unit weld band.
			const idVec3 a = points[ 1 ] - points[ 0 ], b = points[ 2 ] - points[ 0 ];
			const float	 perimeter = a.Length( ) + b.Length( ) + ( b - a ).Length( );
			if ( a.Cross( b ).Length( ) <= 0.125f * perimeter ) {
				facets.include.Append( false );
				continue;
			}
			bool supported;
			if ( !CheckPoints( bsp, face.shader, points, 3, &projection, work, supported ) )
				return false;
			facets.include.Append( !supported );
			hasBrush |= supported;
			if ( !supported )
				++kept;
		}
		if ( kept && hasBrush )
			facets.offsets[ id ] = start;
		else
			facets.include.SetNum( start, false );
		return true;
	}

	// Allow welded vertices to stray from the drawing plane. Mere contact
	// with an adjacent edge cannot cover a triangle on the other side.
	bool CheckPoints( const bspView_t &bsp, int shader, const idVec3 *points, int count,
					  const brushProjection_t *projection, uint64_t &work, bool &supported ) const {
		supported = true;
		// Usually the fitted brush already covers this triangle. Only
		// search siblings when the batch extends beyond that brush.
		const bool		facet  = projection != NULL;
		const int		head   = supportHead[ shader ];
		const support_t fitted = { facet ? projection->brush : -1, facet ? projection->plane : -1, head, head };
		for ( int at = facet ? -2 : head; at != -1; ) {
			const support_t &candidate = at == -2 ? fitted : supports[ at ];
			at						   = candidate.next;
			bspPlane_t		 plane;
			if ( !work || !bsp.ReadPlane( candidate.plane, plane ) )
				return false;
			--work;
			const idVec3 normal( plane.normal[ 0 ], plane.normal[ 1 ], plane.normal[ 2 ] );
			int			 j = 0;
			for ( ; j < count; ++j ) {
				if ( idMath::Fabs( points[ j ] * normal - plane.distance ) > ( facet ? 0.5f : 0.125f ) )
					break;
			}
			if ( j < count ) {
				at = candidate.nextPlane;
				continue;
			}
			bspBrush_t brush;
			if ( !bsp.ReadBrush( candidate.brush, brush ) )
				return false;
			int k = 0;
			for ( ; k < brush.sideCount; ++k ) {
				bspBrushSide_t side;
				if ( !work || !bsp.ReadBrushSide( brush.firstSide + k, side ) || !bsp.ReadPlane( side.plane, plane ) )
					return false;
				--work;
				// A coplanar neighbour can touch the whole draw along one
				// edge. Require interior overlap for orphan draws too.
				if ( side.plane == candidate.plane )
					continue;
				const idVec3 bound( plane.normal[ 0 ], plane.normal[ 1 ], plane.normal[ 2 ] );
				for ( j = 0; j < count; ++j ) {
					if ( points[ j ] * bound - plane.distance <= -0.001f )
						break;
				}
				if ( j == count )
					break;
			}
			if ( k == brush.sideCount )
				return true;
		}
		supported = false;
		return true;
	}

	bool IsPane( int source ) const {
		return pane[ source ];
	}

	// A nonblocking face can span several disconnected or concave batches.
	// Keep the indexed drawing when a convex render brush cannot represent
	// it. Raven can merge sides from different brushes into one explicitly
	// linked planar batch. Unlinked siblings must also fit the entire hull.
	bool IndexPanes( const bspView_t &bsp, const collisionHull_t &hull, const collisionSide_t &side,
					 const mapSettings_t &settings, mapReport_t &report ) {
		if ( !( side.shader.contents & raven::CONTENTS_TRANSLUCENT ) ) {
			return true;
		}
		const idVec3 normal( side.plane.normal[ 0 ], side.plane.normal[ 1 ], side.plane.normal[ 2 ] );
		for ( int id = side.source.surface; id >= 0;
			  id	 = HasBrushLink( id ) ? First( side.source.shader ) : Next( id ) ) {
			if ( pane[ id ] || ( *settings.nativeSurfaces )[ id ] || owners[ id ] ) {
				continue;
			}
			bspSurface_t face;
			if ( !bsp.ReadSurface( id, face ) ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
			if ( face.type != MST_PLANAR || face.shader != side.source.shader || face.indexCount < 3 ) {
				continue;
			}
			const bool linked = id == side.source.surface;
			bool match = true;
			for ( int j = 0; j < face.vertexCount && match; ++j ) {
				if ( !ChargeBrushWork( 1u + hull.sides.Num( ), settings, report ) ) {
					return false;
				}
				bspVertex_t v;
				if ( !bsp.ReadVertex( face.firstVertex + j, v ) ) {
					report.error = MAP_BAD_INPUT;
					return false;
				}
				const idVec3 pos( v.xyz[ 0 ], v.xyz[ 1 ], v.xyz[ 2 ] );
				match = normal * idVec3( v.normal[ 0 ], v.normal[ 1 ], v.normal[ 2 ] ) >= 0.99999f;
				for ( int k = 0; k < hull.sides.Num( ) && match; ++k ) {
					if ( linked && &hull.sides[ k ] != &side ) {
						continue;
					}
					const bspPlane_t &plane = hull.sides[ k ].plane;
					const idVec3	  n( plane.normal[ 0 ], plane.normal[ 1 ], plane.normal[ 2 ] );
					const float		  distance = n * pos - plane.distance;
					const float		  tolerance =
						( idMath::Fabs( n.x ) + idMath::Fabs( n.y ) + idMath::Fabs( n.z ) ) / 16.0f + 0.0005f;
					match = ( &hull.sides[ k ] == &side ? idMath::Fabs( distance ) : distance ) <= tolerance;
				}
			}
			pane[ id ] = match;
		}
		return true;
	}

public:
	const idList<unsigned char> &Owners( ) const {
		return owners;
	}

	bool Build( const bspView_t &bsp, int modelIndex, const siblingUV_t *modes, uint64_t &work ) {
		uvModes = modes;
		bspModel_t model;
		if ( !bsp.ReadModel( modelIndex, model ) ) {
			return false;
		}
		const int	   sides = bsp.RecordCount( LUMP_BRUSH_SIDES );
		const uint64_t cost	 = uint64_t( sides ) + model.surfaceCount;
		if ( cost > work ) {
			return false;
		}
		work -= cost;
		head.SetNum( bsp.RecordCount( LUMP_SHADERS ) );
		next.SetNum( bsp.RecordCount( LUMP_SURFACES ) );
		owners.SetNum( next.Num( ) );
		pane.SetNum( next.Num( ) );
		ownerSide.SetNum( next.Num( ) );
		ownerBrush.SetNum( next.Num( ) );
		depth.SetNum( next.Num( ) );
		for ( int i = 0; i < head.Num( ); ++i ) {
			head[ i ] = -1;
		}
		for ( int i = 0; i < next.Num( ); ++i ) {
			pane[ i ]		= false;
			next[ i ]		= -1;
			owners[ i ]		= 0;
			ownerSide[ i ]	= -1;
			ownerBrush[ i ] = -1;
			depth[ i ]		= 0;
		}
		for ( int i = 0; i < sides; ++i ) {
			bspBrushSide_t side;
			if ( !bsp.ReadBrushSide( i, side ) ) {
				return false;
			}
			if ( side.surface >= 0 && side.surface < next.Num( ) ) {
				next[ side.surface ] = -2;
			}
		}
		for ( int i = model.firstSurface; i < model.firstSurface + model.surfaceCount; ++i ) {
			bspSurface_t surface;
			if ( !bsp.ReadSurface( i, surface ) ) {
				return false;
			}
			if ( next[ i ] == -2 || surface.type != MST_PLANAR || surface.indexCount < 3 ) {
				continue;
			}
			next[ i ]			   = head[ surface.shader ];
			head[ surface.shader ] = i;
		}
		return true;
	}

	bool Match( const bspView_t &bsp, const collisionHull_t &hull, const collisionSide_t &side,
				const float matrix[ 2 ][ 3 ], const mapSettings_t &settings, mapReport_t &report, bool renderOnly ) {
		if ( head[ side.source.shader ] < 0 ) {
			return true;
		}
		const idVec3   normal( side.plane.normal[ 0 ], side.plane.normal[ 1 ], side.plane.normal[ 2 ] );
		idMapBrushSide basis;
		basis.SetPlane( idPlane( normal, side.plane.distance ) );
		const idVec3 rows[ 2 ] = { idVec3( matrix[ 0 ][ 0 ], matrix[ 0 ][ 1 ], matrix[ 0 ][ 2 ] ),
								   idVec3( matrix[ 1 ][ 0 ], matrix[ 1 ][ 1 ], matrix[ 1 ][ 2 ] ) };
		basis.SetTextureMatrix( rows );
		idVec4 axes[ 2 ];
		basis.GetTextureVectors( axes );
		idList<int> candidates;
		for ( int i = head[ side.source.shader ]; i >= 0; i = next[ i ] ) {
			bspSurface_t surface;
			if ( !bsp.ReadSurface( i, surface ) ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
			bool  match		 = true;
			float shift[ 2 ] = { };
			for ( int v = 0; v < surface.vertexCount && match; ++v ) {
				const uint64_t cost = hull.sides.Num( ) + 1;
				if ( cost > settings.geometry.limits.maximumReferences - report.references ) {
					report.error		  = MAP_GEOMETRY_ERROR;
					report.geometry.error = GEOMETRY_WORK_LIMIT;
					return false;
				}
				report.references += cost;
				bspVertex_t vertex;
				if ( !bsp.ReadVertex( surface.firstVertex + v, vertex ) ) {
					report.error = MAP_BAD_INPUT;
					return false;
				}
				const idVec3 pos( vertex.xyz[ 0 ], vertex.xyz[ 1 ], vertex.xyz[ 2 ] );
				const float	 distance = normal * pos - side.plane.distance;
				const float	 tolerance =
					( idMath::Fabs( normal.x ) + idMath::Fabs( normal.y ) + idMath::Fabs( normal.z ) ) / 16.0f +
					0.0005f;
				if ( idMath::Fabs( distance ) > tolerance ||
					 normal * idVec3( vertex.normal[ 0 ], vertex.normal[ 1 ], vertex.normal[ 2 ] ) < 0.99f ) {
					match = false;
					break;
				}
				for ( int c = 0; c < 2; ++c ) {
					const float delta = axes[ c ].ToVec3( ) * pos + axes[ c ].w - vertex.st[ c ];
					// Render-only faces can retain a separate projection for each fragment.
					if ( v == 0 && ( renderOnly || uvModes[ surface.shader ] == SIBLING_UV_REPEAT ) ) {
						shift[ c ] = idMath::Rint( delta );
					}
					if ( idMath::Fabs( delta - shift[ c ] ) > 0.001f ) {
						match = false;
						break;
					}
				}
				for ( int k = 0; k < hull.sides.Num( ) && match; ++k ) {
					const bspPlane_t &plane = hull.sides[ k ].plane;
					const idVec3	  n( plane.normal[ 0 ], plane.normal[ 1 ], plane.normal[ 2 ] );
					const float		  epsilon =
						( idMath::Fabs( n.x ) + idMath::Fabs( n.y ) + idMath::Fabs( n.z ) ) / 16.0f + 0.0005f;
					match = n * pos - plane.distance <= epsilon;
				}
			}
			if ( match ) {
				candidates.Append( i );
			}
		}
		if ( candidates.Num( ) == 0 ) {
			return true;
		}
		idList<int> frontier;
		frontier.Append( side.source.surface );
		for ( int wave = 1; frontier.Num( ) != 0; ++wave ) {
			idList<int> nextWave;
			for ( int f = 0; f < frontier.Num( ); ++f ) {
				bspSurface_t seed;
				idWinding	 boundary;
				if ( !bsp.ReadSurface( frontier[ f ], seed ) ||
					 !FragmentWinding( bsp, seed, normal, boundary, settings, report ) ) {
					if ( report.error != MAP_OK ) {
						return false;
					}
					continue;
				}
				for ( int c = candidates.Num( ) - 1; c >= 0; --c ) {
					const int	 id = candidates[ c ];
					bspSurface_t fragment;
					idWinding	 other;
					if ( !bsp.ReadSurface( id, fragment ) ||
						 !FragmentWinding( bsp, fragment, normal, other, settings, report ) ) {
						if ( report.error != MAP_OK ) {
							return false;
						}
						continue;
					}
					if ( !ChargeBrushWork( uint64_t( boundary.GetNumPoints( ) ) * other.GetNumPoints( ), settings,
										   report ) ) {
						return false;
					}
					if ( !SharedFragmentEdge( boundary, other ) ) {
						continue;
					}
					if ( owners[ id ] == 0 ) {
						ownerBrush[ id ] = hull.sourceBrush;
						ownerSide[ id ]	 = side.sourceSide;
						depth[ id ]		 = wave;
						owners[ id ]	 = 1;
					} else if ( ownerSide[ id ] != side.sourceSide ) {
						owners[ id ] = 2;
					}
					nextWave.Append( id );
					candidates.RemoveIndex( c );
				}
			}
			frontier.Swap( nextWave );
		}
		return true;
	}
};

static bool TranslationOnly( const idMaterial &material ) {
	const int size = material.GetTextLength( );
	if ( size <= 0 || size > 1024 * 1024 ) {
		return false;
	}
	idList<char> text;
	text.SetNum( size + 1 );
	material.GetText( text.Ptr( ) );
	idLexer lexer;
	lexer.SetFlags( LEXFL_NOFATALERRORS );
	lexer.LoadMemory( text.Ptr( ), size, material.GetName( ) );
	idToken token;
	bool	scroll = false;
	while ( lexer.ReadToken( &token ) ) {
		if ( !token.Icmp( "scale" ) || !token.Icmp( "centerScale" ) || !token.Icmp( "rotate" ) ||
			 !token.Icmp( "shear" ) ) {
			return false;
		}
		if ( !token.Icmp( "scroll" ) || !token.Icmp( "translate" ) ) {
			scroll = true;
		}
	}
	return scroll && !lexer.HadError( );
}

static siblingUV_t SiblingMaterialUV( const idMaterial *material ) {
	if ( material == NULL || ( material->Deform( ) != DFRM_NONE && material->Deform( ) != DFRM_EXPAND ) ||
		 material->GetNumStages( ) == 0 ) {
		return SIBLING_UV_UNSUPPORTED;
	}
	bool repeating = true;
	for ( int i = 0; i < material->GetNumStages( ); ++i ) {
		const ::shaderStage_t *stage = material->GetStage( i );
		if ( stage->newStage != NULL || stage->vertexColor != SVC_IGNORE ) {
			return SIBLING_UV_UNSUPPORTED;
		}
		const idImage *image = stage->texture.image;
		// Animated scroll preserves integer UV offsets. A dynamic scale or rotation does not.
		if ( stage->texture.hasMatrix && !TranslationOnly( *material ) ) {
			repeating = false;
		}
		if ( image == NULL ) {
			repeating = false;
		} else if ( image->GetRepeat( ) != TR_REPEAT && idStr::Icmp( image->GetName( ), "_white" ) &&
					idStr::Icmp( image->GetName( ), "_flat" ) && idStr::Icmp( image->GetName( ), "_black" ) ) {
			repeating = false;
		}
	}
	return repeating ? SIBLING_UV_REPEAT : SIBLING_UV_EXACT;
}

static bool TexturedBrushSide( const bspView_t &bsp, const collisionHull_t &hull, const collisionSide_t &side,
							   const bspSurface_t &surface, float matrix[ 2 ][ 3 ], const mapSettings_t &settings,
							   mapReport_t &report, float *blendPlane, bool renderOnly ) {
	if ( settings.brushSiblings->SharedDraw( side.source.surface ) ) {
		return false;
	}
	if ( blendPlane ) {
		return BrushTextureMatrix( bsp, side, surface, matrix, settings, report, &hull, blendPlane );
	}
	if ( settings.academyScene && surface.type == MST_PLANAR ) {
		if ( side.source.surface != 0 && BrushTextureMatrix( bsp, side, surface, matrix, settings, report ) ) {
			return settings.brushSiblings->Match( bsp, hull, side, matrix, settings, report, renderOnly );
		}
		return report.error == MAP_OK && BrushTextureMatrix( bsp, side, surface, matrix, settings, report, &hull );
	}
	if ( surface.type == MST_TRIANGLE_SOUP ) {
		return BrushTextureMatrix( bsp, side, surface, matrix, settings, report, &hull );
	}
	return BrushTextureMatrix( bsp, side, surface, matrix, settings, report ) &&
		   settings.brushSiblings->Match( bsp, hull, side, matrix, settings, report, renderOnly );
}

// Bound a render-only brush by the retail draw winding. A single side can
// cover several clipped fragments, particularly on translucent liquids.
static bool NonBlockingFace( const bspView_t &bsp, const collisionHull_t &hull, const collisionSide_t &side,
							 const bspSurface_t &surface, float matrix[ 2 ][ 3 ], idList<bspPlane_t> &planes,
							 idList<int> *fragments, const mapSettings_t &settings, mapReport_t &report ) {
	if ( settings.brushSiblings->SharedDraw( side.source.surface ) ) {
		return false;
	}
	if ( fragments && !settings.brushSiblings->IndexPanes( bsp, hull, side, settings, report ) ) {
		return false;
	}
	if ( surface.vertexCount < 3 || surface.vertexCount > MAX_BRUSH_UV_VERTICES || surface.indexCount < 3 ||
		 surface.indexCount > 3 * MAX_BRUSH_UV_VERTICES ||
		 !BrushTextureMatrix( bsp, side, surface, matrix, settings, report ) ) {
		return false;
	}
	const idVec3 normal( side.plane.normal[ 0 ], side.plane.normal[ 1 ], side.plane.normal[ 2 ] );
	idWinding	 winding;
	if ( !FragmentWinding( bsp, surface, normal, winding, settings, report ) ) {
		return false;
	}
	idWinding combined;
	combined			   = winding;
	float			  area = winding.GetArea( );
	idList<idWinding> pieces;
	pieces.SetNum( 1 );
	pieces[ 0 ]	   = winding;
	bool separable = true;
	// Do not merge a shifted UV island into the parent projection when
	// stages scale, clamp or otherwise transform the texture coordinates.
	const bool separate = !settings.brushSiblings->CanRepeat( surface.shader );
	for ( int id = fragments ? settings.brushSiblings->First( surface.shader ) : -1; id >= 0;
		  id	 = settings.brushSiblings->Next( id ) ) {
		if ( settings.brushSiblings->Owners( )[ id ] != 1 || settings.brushSiblings->Side( id ) != side.sourceSide ) {
			continue;
		}
		bspSurface_t fragment;
		idWinding	 part;
		if ( !bsp.ReadSurface( id, fragment ) || !FragmentWinding( bsp, fragment, normal, part, settings, report ) ) {
			return false;
		}
		for ( int k = 0; k < pieces.Num( ); ++k ) {
			bool apart = false;
			if ( !ChargeBrushWork( 2u * uint64_t( pieces[ k ].GetNumPoints( ) + part.GetNumPoints( ) ) *
									   ( pieces[ k ].GetNumPoints( ) + part.GetNumPoints( ) ),
								   settings, report ) ) {
				return false;
			}
			for ( int orientation = 0; orientation < 2 && !apart; ++orientation ) {
				const idWinding &a = orientation ? part : pieces[ k ];
				const idWinding &b = orientation ? pieces[ k ] : part;
				for ( int j = 0; j < a.GetNumPoints( ) && !apart; ++j ) {
					const idVec3 start	= a[ j ].ToVec3( );
					const idVec3 end	= a[ ( j + 1 ) % a.GetNumPoints( ) ].ToVec3( );
					idVec3		 inward = normal.Cross( end - start );
					inward.Normalize( );
					if ( inward * ( a.GetCenter( ) - start ) < 0 ) {
						inward = -inward;
					}
					apart = true;
					for ( int v = 0; v < b.GetNumPoints( ); ++v ) {
						if ( b[ v ].ToVec3( ) != end && inward * ( b[ v ].ToVec3( ) - start ) > 0.00001f ) {
							apart = false;
							break;
						}
					}
				}
			}
			if ( !apart ) {
				separable = false;
				break;
			}
		}
		if ( !separable ) {
			fragments->Clear( );
			break;
		}
		if ( separate ) {
			fragments->Append( id );
		}
		pieces.SetNum( pieces.Num( ) + 1 );
		pieces[ pieces.Num( ) - 1 ] = part;
		area += part.GetArea( );
		for ( int v = 0; v < part.GetNumPoints( ); ++v ) {
			combined.AddToConvexHull( part[ v ].ToVec3( ), normal, 0.00001f );
		}
	}
	if ( !separate && separable && idMath::Fabs( combined.GetArea( ) - area ) <= Max( 0.0001f, area * 0.000002f ) ) {
		winding = combined;
	}
	planes.Clear( );
	planes.Append( side.plane );
	for ( int i = 0; i < hull.sides.Num( ); ++i ) {
		const collisionSide_t &back = hull.sides[ i ];
		if ( back.sourceSide != side.sourceSide && !back.compilerBevel ) {
			planes.Append( back.plane );
		}
	}
	const idVec3 center = winding.GetCenter( );
	for ( int i = 0; i < winding.GetNumPoints( ); ++i ) {
		const idVec3 &a = winding[ i ].ToVec3( );
		const idVec3 &b = winding[ ( i + 1 ) % winding.GetNumPoints( ) ].ToVec3( );
		idVec3		  n = normal.Cross( b - a );
		if ( n.Normalize( ) == 0 ) {
			return false;
		}
		if ( n * ( center - a ) > 0 ) {
			n = -n;
		}
		bspPlane_t edge		= { { n.x, n.y, n.z }, n * a };
		bool	   parallel = false;
		for ( int j = 1; j < planes.Num( ); ++j ) {
			const float *v = planes[ j ].normal;
			if ( n.Compare( idVec3( v[ 0 ], v[ 1 ], v[ 2 ] ), 0.000001f ) ) {
				planes[ j ].distance = Min( planes[ j ].distance, edge.distance );
				parallel			 = true;
				break;
			}
		}
		if ( !parallel ) {
			planes.Append( edge );
		}
	}
	return true;
}
