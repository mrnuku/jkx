// Copyright (C) 2026 JKX
// CElectricity supplies one frame seed, one growth endpoint and one side
// vector. A fork shares all three and consumes the parent's remaining budget.
struct ravenBolt_t {
	srfTriangles_t *tri;
	const idMat3   &axis;
	const idMat3   &inverse;
	idVec3			side;
	idVec3			tip;
	idVec3			jitter;
	dword			color;
	int				step;
	bool			taper;
	int				forks;
	unsigned int	seed;
	idRandom2		shape;

	void Basis( const idVec3 &forward, idVec3 &right, idVec3 &up ) const {
		// MakeNormalVectors uses the world direction. Converting only the
		// resulting offset keeps the mesh in the effect's local frame.
		const idVec3 world = axis * forward;
		right.Set( world.z, -world.x, world.y );
		right -= world * ( right * world );
		right.Normalize( );
		right = inverse * right;
		up	  = right.Cross( forward );
	}

	void ApplyShape( const idVec3 &a, const idVec3 &b, float ra, float rb, int depth, float ta, float tb ) {
		const bool arena = step == 20;
		if ( depth == 0 ) {
			// MP restarts the texture at every fine segment. SP carries the
			// texture coordinate through all subdivisions of one coarse step.
			const int base = tri->numVerts;
			SetDrawVert( tri->verts[ base ], a + side * ra, 0, arena ? 0 : ta, color );
			SetDrawVert( tri->verts[ base + 1 ], a - side * ra, 1, arena ? 0 : ta, color );
			SetDrawVert( tri->verts[ base + 2 ], b + side * rb, 0, arena ? 1 : tb, color );
			SetDrawVert( tri->verts[ base + 3 ], b - side * rb, 1, arena ? 1 : tb, color );
			tri->numVerts += 4;
			static const int indices[] = { 0, 1, 2, 2, 1, 3 };
			for ( int i = 0; i < 6; ++i ) {
				tri->indexes[ tri->numIndexes++ ] = base + indices[ i ];
			}
			return;
		}

		// CreateShape places the second kink on the opposite side of the
		// line. Only MP jitters the fractions along the forward axis.
		const float first	= arena ? 0.66f + shape.CRandomFloat( ) * 0.1f : 0.66f;
		const float x		= openq4::bse::BoltShapeOffset( arena, shape.CRandomFloat( ) );
		const float y		= openq4::bse::BoltShapeOffset( arena, shape.CRandomFloat( ) );
		const float second	= arena ? 0.33f + shape.CRandomFloat( ) * 0.1f : 0.33f;
		const float x2		= -x + shape.CRandomFloat( ) * 0.02f;
		const float y2		= -y + shape.CRandomFloat( ) * 0.02f;
		idVec3		forward = b - a;
		idVec3		right;
		idVec3		up;
		const float scale = forward.Normalize( ) * 0.7f;
		Basis( forward, right, up );
		const idVec3 p	= a * first + b * ( 1 - first ) + ( right * x + up * y ) * scale;
		const idVec3 q	= a * second + b * ( 1 - second ) + ( right * x2 + up * y2 ) * scale;
		const float	 rp = ra * 0.666f + rb * 0.333f;
		const float	 rq = ra * 0.333f + rb * 0.666f;
		const float	 tp = ta * 0.666f + tb * 0.333f;
		const float	 tq = ta * 0.333f + tb * 0.666f;
		ApplyShape( a, p, ra, rp, depth - 1, ta, tp );
		ApplyShape( q, p, rp, rq, depth - 1, tq, tp );
		ApplyShape( q, b, rq, rb, depth - 1, tq, tb );
	}

	void Draw( const idVec3 &start, const idVec3 &end, float radius ) {
		idVec3 forward = end - start;
		idVec3 right;
		idVec3 up;
		float  distance = forward.Normalize( );
		if ( step == 16 ) {
			distance = Min( distance, 2000.0f );
		}
		Basis( forward, right, up );
		idVec3	  offset	= inverse * idVec3( 10, 10, 10 );
		idVec3	  old		= start;
		float	  oldRadius = radius;
		const int quads		= openq4::bse::BoltQuads( step );
		for ( int i = step; i <= distance; i += step ) {
			if ( !HasTriCapacity( tri, quads * 4, quads * 6 ) ) {
				return;
			}
			const float fraction = openq4::bse::BoltFraction( i, distance, step );
			offset += forward * ( openq4::bse::BoltOffset( seed ) * jitter.x );
			offset += right * ( openq4::bse::BoltOffset( seed ) * jitter.y );
			offset += up * ( openq4::bse::BoltOffset( seed ) * jitter.z );
			const idVec3 current   = ( start + offset ) * ( 1 - fraction ) + end * fraction;
			const float	 newRadius = taper ? radius * openq4::bse::BoltRadiusScale( fraction ) : radius;
			ApplyShape( current, old, newRadius, oldRadius, step == 16 ? 2 : 1, 0, 1 );
			if ( forks > 0 && openq4::bse::BoltBranches( forks, fraction, openq4::bse::BoltDraw( seed ) ) ) {
				--forks;
				idVec3 scatter;
				for ( int j = 0; j < 3; ++j ) {
					scatter[ j ] = openq4::bse::BoltOffset( seed ) * 80;
				}
				Draw( current, ( current + tip ) * 0.5f + inverse * scatter, newRadius );
			}
			old		  = current;
			oldRadius = newRadius;
		}
	}
};
