// Copyright (C) 2026 JKX
static void PublishMissionSummaryJK2( idUserInterface &gui ) {
	// CG_DrawInformation gives the opening text priority over completion.
	const bool summary = !gui.State( ).GetBool( "classic_opening" ) && *gui.GetStateString( "jk2Summary4" );
	gui.SetStateBool( "jk.summary", summary );
	gui.SetStateBool( "jk.saber", summary && *gui.GetStateString( "jk2Summary12" ) );
	gui.StateChanged( common->GetPresentationTime( ) );
}

// The old map has already shut down when the loading GUI is presented.
// Consume the outgoing summary once, never ask the incoming player for it.
static void TransferMissionSummaryJK2( idDict &info, idUserInterface *gui ) {
	for ( int i = 4; i <= 25; ++i ) {
		const idStr key = va( "jk2Summary%d", i );
		if ( gui ) {
			gui->SetStateString( key, info.GetString( key ) );
		}
		info.Delete( key );
	}
	if ( gui ) {
		PublishMissionSummaryJK2( *gui );
	}
}

static float DrawSummaryTextJK2( const char *text, float x, float y, float width, float height, const idVec4 &color,
								 bool centered = false ) {
	idList<uiHudPrimitive_t> glyphs;
	uiManager->BuildHudText( text, .18f, 1024, 15, glyphs );
	if ( !glyphs.Num( ) ) {
		return 0.f;
	}
	float left	= 1024.f;
	float right = 0.f;
	for ( int i = 0; i < glyphs.Num( ); ++i ) {
		for ( int j = 0; j < 4; ++j ) {
			left  = Min( left, glyphs[ i ].points[ j ].x );
			right = Max( right, glyphs[ i ].points[ j ].x );
		}
	}
	const float scale  = Min( height / 15.f, width / Max( 1.f, right - left ) );
	const float origin = centered ? .5f * ( left + right ) : left;
	renderSystem->SetColor( color );
	for ( int i = 0; i < glyphs.Num( ); ++i ) {
		const uiHudPrimitive_t &glyph = glyphs[ i ];
		idVec2					quad[ 4 ];
		for ( int j = 0; j < 4; ++j ) {
			quad[ j ].Set( x + ( glyph.points[ j ].x - origin ) * scale, y + glyph.points[ j ].y * scale );
		}
		const idVec2 uv[] = { idVec2( glyph.uv.x, glyph.uv.y ), idVec2( glyph.uv.z, glyph.uv.y ),
							  idVec2( glyph.uv.z, glyph.uv.w ), idVec2( glyph.uv.x, glyph.uv.w ) };
		renderSystem->DrawStretchTri( quad[ 0 ], quad[ 3 ], quad[ 2 ], uv[ 0 ], uv[ 3 ], uv[ 2 ], glyph.material );
		renderSystem->DrawStretchTri( quad[ 0 ], quad[ 2 ], quad[ 1 ], uv[ 0 ], uv[ 2 ], uv[ 1 ], glyph.material );
	}
	return ( right - left ) * scale;
}
