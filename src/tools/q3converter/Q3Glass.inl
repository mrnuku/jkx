// Copyright (C) 2026 JKX
// RE_GetBModelVerts ranks the first four points of each planar face by
// the sum of squared triangle areas. The viewer picks between the two
// largest faces at the instant of the break, not during conversion.
static float GlassTriangleScore( const float *a, const float *b, const float *c ) {
	float score = 0;
	for ( int i = 0; i < 3; ++i ) {
		const int	j	  = ( i + 1 ) % 3;
		const float cross = ( a[ i ] - b[ i ] ) * ( a[ j ] - c[ j ] ) - ( a[ j ] - b[ j ] ) * ( a[ i ] - c[ i ] );
		score += cross * cross * 0.0625f;
	}
	return score;
}

static bool WriteGlassFaces( mapWriter_t &out, const bspView_t &bsp, const bspModel_t &model,
							 const mapScriptRunner_t &runner, bool arena ) {
	if ( !runner.glassMaterial[ 0 ] ) {
		return true;
	}

	struct face_t {
		float		score;
		bspVertex_t vertices[ 4 ];
	};

	face_t best[ 2 ] = { };
	for ( int i = 0; i < model.surfaceCount; ++i ) {
		bspSurface_t surface;
		if ( !bsp.ReadSurface( model.firstSurface + i, surface ) ) {
			return false;
		}
		if ( surface.type != MST_PLANAR || surface.vertexCount < 4 ) {
			continue;
		}
		face_t face;
		for ( int j = 0; j < 4; ++j ) {
			if ( !bsp.ReadVertex( surface.firstVertex + j, face.vertices[ j ] ) ) {
				return false;
			}
		}
		const bspVertex_t *v = face.vertices;
		face.score			 = floorf( GlassTriangleScore( v[ 0 ].xyz, v[ 1 ].xyz, v[ 3 ].xyz ) +
									   GlassTriangleScore( v[ 2 ].xyz, v[ 1 ].xyz, v[ 3 ].xyz ) );
		if ( !bspView_t::FloatIsFinite( face.score ) ) {
			return false;
		}
		if ( face.score > best[ 0 ].score ) {
			best[ 1 ] = best[ 0 ];
			best[ 0 ] = face;
		} else if ( face.score >= best[ 1 ].score ) {
			best[ 1 ] = face;
		}
	}
	if ( best[ 0 ].score == 0 ) {
		return true;
	}
	out.Text( "\"mtr_glass\" \"" );
	out.Text( runner.glassMaterial );
	out.Text( "\"\n" );
	if ( !arena && !idStr::Icmpn( runner.glassMaterial, "textures/", 9 ) ) {
		out.Text( "\"fx_glass_impact\" \"effects/" );
		out.Text( runner.glassMaterial + 9 );
		out.Text( "_impact\"\n" );
	}
	for ( int i = 0; i < 2 && best[ i ].score > 0; ++i ) {
		out.VectorKey( i ? "glass_normal1" : "glass_normal0", best[ i ].vertices[ 0 ].normal );
		for ( int j = 0; j < 4; ++j ) {
			char key[ 24 ];
			idStr::snPrintf( key, sizeof( key ), "glass_vertex%d", i * 4 + j );
			out.VectorKey( key, best[ i ].vertices[ j ].xyz );
		}
	}
	return true;
}
