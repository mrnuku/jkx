// Copyright (C) 2026 JKX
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

static void DrawMissionSummaryJK2( idUserInterface &gui, const idMaterial *white ) {
	if ( !*gui.GetStateString( "jk2Summary4" ) ) {
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( true );
	const bool saber = *gui.GetStateString( "jk2Summary12" ) != 0;
	renderSystem->SetColor4( 0, 0, 0, .86f );
	renderSystem->DrawStretchPic( 36, 40, 568, saber ? 300 : 134, 0, 0, 1, 1, white );
	const idVec4	  gold( 1, .84f, .52f, 1 );
	const idLangDict *language = common->GetLanguageDict( );
	DrawSummaryTextJK2( language->GetString( "#str_90067103" ), 320, 53, 480, 23, gold, true );
	for ( int i = 4; i <= ( saber ? 25 : 10 ); ++i ) {
		if ( i == 5 ) {
			continue;
		}
		const float x	  = i < 8 ? 75 : i < 19 ? 404 : 140;
		const float y	  = i < 8	 ? 86 + 18 * ( i - 4 - ( i == 6 ) )
							: i < 11 ? 86 + 18 * ( i - 8 )
									 : 180 + 18 * ( i < 19 ? i - 11 : i - 19 );
		const char *label = language->GetString( va( "#str_%d", 90067100 + i ) );
		if ( i == 11 || i == 19 ) {
			DrawSummaryTextJK2( label, x, y, 184, 13, colorWhite );
			continue;
		}
		const float offset = DrawSummaryTextJK2( label, x, y, x == 404 ? 125 : 200, 13, gold ) + 5;
		DrawSummaryTextJK2( gui.GetStateString( va( "jk2Summary%d", i ) ), x + offset, y, 590 - x - offset, 13,
							colorWhite );
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
