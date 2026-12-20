// Preserve the authored convex volumes. INSIDE and OUTSIDE are renderer
// contents, so adding them to the player collision hull would change movement.
static bool WriteWeatherMarkers( mapWriter_t &out, const bspView_t &bsp, const bspModel_t &model,
								 const mapSettings_t &settings ) {
	if ( !settings.academyScene &&
		 ( settings.multiplayerArena || !( settings.jk2Campaign || settings.jk2TavionDuel ) ) ) {
		return true;
	}
	uint64_t work = settings.geometry.limits.maximumReferences;
	for ( int i = 0; i < model.brushCount; ++i ) {
		bspBrush_t	brush;
		bspShader_t shader;
		if ( !bsp.ReadBrush( model.firstBrush + i, brush ) || !bsp.ReadShader( brush.shader, shader ) ) {
			return false;
		}
		const unsigned int flags = shader.contents & ( raven::CONTENTS_OUTSIDE | raven::CONTENTS_INSIDE );
		if ( !flags ) {
			continue;
		}
		if ( brush.sideCount < 4 || uint64_t( brush.sideCount ) > work ) {
			return false;
		}
		work -= brush.sideCount;
		// Split long hulls at plane boundaries, well below a map token's limit.
		for ( int j = 0; j < brush.sideCount; ++j ) {
			bspBrushSide_t side;
			bspPlane_t	   plane;
			if ( !bsp.ReadBrushSide( brush.firstSide + j, side ) || !bsp.ReadPlane( side.plane, plane ) ) {
				return false;
			}
			if ( j % 12 == 0 ) {
				out.Text( "\"weatherBrush_" );
				out.Integer( model.firstBrush + i );
				out.Text( "_" );
				out.Integer( j / 12 );
				out.Text( flags & raven::CONTENTS_OUTSIDE ? "\" \"outside" : "\" \"inside" );
			}
			for ( int axis = 0; axis < 3; ++axis ) {
				out.Text( " " );
				out.Scalar( plane.normal[ axis ] );
			}
			out.Text( " " );
			out.Scalar( plane.distance );
			if ( ( j % 12 == 11 || j + 1 == brush.sideCount ) && !out.Text( "\"\n" ) ) {
				return false;
			}
		}
	}
	return true;
}
