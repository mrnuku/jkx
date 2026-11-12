// Shared SP/MP presentation; Quake 4 SDK EULA, see src/game/LICENSE.

namespace {
struct subtitleGlyphMeasure_t {
	const idStr &fontName;
	float size;
	float textScale;

	int operator()( const char *text, int available, float &advance ) const {
		unsigned int scalar = 0;
		const int bytes = LangDict_NextCodePoint( text, available, scalar );
		renderFontGlyph_t glyph;
		advance = renderSystem->GetRetainedFontGlyph( fontName.c_str( ), 48, scalar, glyph )
					  ? glyph.advance * size * textScale / 48.0f
					  : size * textScale;
		return bytes;
	}
};
}

void idPlayerView::ResetSubtitles( ) {
	if ( subtitleGui != NULL ) {
		uiManager->DeAlloc( subtitleGui );
	}
	subtitleGui = NULL;
	for ( int i = 0; i < 2; ++i ) {
		subtitleCacheText[ i ].Clear( );
		subtitlePages[ i ].Clear( );
	}
}

void idPlayerView::DrawSubtitles( ) {
	if ( player == NULL || gameLocal.skipCinematic || !cvarSystem->GetCVarBool( "ui_subtitles" ) ) {
		return;
	}
	idSoundWorld *world = soundSystem->GetSoundWorldFromId( SOUNDWORLD_GAME );
	if ( world == NULL ) {
		return;
	}
	soundSubtitle_t cues[ 2 ];
	const int count = world->GetSubtitles( cues, 2 );
	if ( count == 0 ) {
		return;
	}
	if ( subtitleGui == NULL ) {
		subtitleGui = uiManager->FindGui( "guis/hud/subtitles.q4ui", true, true );
	}
	if ( subtitleGui == NULL ) {
		return;
	}

	const float textScale = idMath::ClampFloat( 0.75f, 2.0f, cvarSystem->GetCVarFloat( "ui_retainedTextScale" ) );
	const float size = 17.0f * idMath::ClampFloat( 1.0f, 2.0f, cvarSystem->GetCVarFloat( "ui_subtitleScale" ) );
	// Match the document's 720-high canvas without a minimum width, including
	// a portrait display and the headset's common virtual HUD surface.
	const float width = Min( 1040.0f, 720.0f * renderSystem->GetScreenWidth() / Max( 1, renderSystem->GetScreenHeight() ) * 0.84f );
	const float pitch = size * textScale * 1.4f;
	subtitleGui->SetStateFloat( "width", width );
	subtitleGui->SetStateFloat( "x", ( 720.0f * renderSystem->GetScreenWidth( ) / Max( 1, renderSystem->GetScreenHeight( ) ) - width ) * 0.5f );
	subtitleGui->SetStateFloat( "size", size );
	subtitleGui->SetStateFloat( "pitch", pitch );
	subtitleGui->SetStateFloat( "background", idMath::ClampFloat( 0, 1, cvarSystem->GetCVarFloat( "ui_subtitleBackground" ) ) );
	renderFontMetrics_t metrics;
	idStr fontName = va( "fonts/%s/lowpixel", cvarSystem->GetCVarString( "sys_lang" ) );
	if ( !renderSystem->GetRetainedFontMetrics( fontName.c_str( ), 48, metrics ) ) {
		fontName = "fonts/english/lowpixel";
	}
	const subtitleGlyphMeasure_t measure = { fontName, size, textScale };

	for ( int line = 0; line < 2; ++line ) {
		subtitleGui->SetStateString( va( "line%d", line ), "" );
		subtitleGui->SetStateString( va( "speaker%d", line ), "" );
		subtitleGui->SetStateFloat( va( "indent%d", line ), 0 );
	}
	int visibleLines = 1;
	for ( int i = 0; i < count; ++i ) {
		const soundSubtitle_t &cue = cues[ i ];
		idStr speaker;
		if ( cvarSystem->GetCVarBool( "ui_subtitleSpeakers" ) ) {
			const int entity = cue.speakerId - 1;
			if ( entity >= 0 && entity < MAX_GENTITIES && gameLocal.entities[ entity ] != NULL &&
				 gameLocal.entities[ entity ]->GetSoundEmitter( ) == cue.emitterIndex ) {
				const char *key = gameLocal.entities[ entity ]->spawnArgs.GetString( "npc_name" );
				const char *name = !idStr::Cmpn( key, "#str_", 5 ) ? common->GetLanguageDict( )->FindString( key ) : key;
				if ( name != NULL ) {
					speaker = name;
				}
			}
			if ( speaker.IsEmpty( ) && cue.radio ) {
				speaker = common->GetLocalizedString( "#str_231312" );
			}
		}
		float speakerWidth = 0.0f;
		if ( !speaker.IsEmpty( ) ) {
			speaker.RemoveColors( );
			speaker += ": ";
			for ( int pos = 0; pos < speaker.Length( ); ) {
				float advance;
				const int bytes = measure( speaker.c_str( ) + pos, speaker.Length( ) - pos, advance );
				pos += Max( 1, bytes );
				speakerWidth += advance;
			}
			speakerWidth = Min( width * 0.3f, speakerWidth + 4 );
		}
		const float available = Max( 16.0f, width - 24 - speakerWidth );
		const int rows = count == 1 ? 2 : 1;
		idStr cacheKey( cue.text );
		cacheKey += fontName;
		if ( subtitleCacheText[ i ] != cacheKey || subtitleCacheWidth[ i ] != available ||
			 subtitleCacheSize[ i ] != size * textScale || subtitleCacheRows[ i ] != rows ) {
			subtitleCacheText[ i ] = cacheKey;
			OpenQ4Subtitles::Paginate( cue.text, available, rows, measure, subtitlePages[ i ] );
			subtitleCacheWidth[ i ] = available;
			subtitleCacheSize[ i ] = size * textScale;
			subtitleCacheRows[ i ] = rows;
		}
		const int page = OpenQ4Subtitles::PageAt( subtitlePages[ i ], cue.timeMsec, cue.durationMsec );
		if ( page < 0 ) {
			continue;
		}
		const OpenQ4Subtitles::Page &shown = subtitlePages[ i ][ page ];
		subtitleGui->SetStateString( va( "speaker%d", i ), speaker.c_str( ) );
		subtitleGui->SetStateFloat( va( "indent%d", i ), speakerWidth );
		subtitleGui->SetStateString( va( "line%d", i ), shown.lines[ 0 ].c_str( ) );
		visibleLines = Max( visibleLines, i + 1 );
		if ( count == 1 && !shown.lines[ 1 ].IsEmpty( ) ) {
			subtitleGui->SetStateString( "line1", shown.lines[ 1 ].c_str( ) );
			subtitleGui->SetStateFloat( "indent1", speakerWidth );
			visibleLines = 2;
		}
	}
	subtitleGui->SetStateFloat( "lines", static_cast<float>( visibleLines ) );
	// Placed once the line count is known: below a portrait cinematic's artwork it hangs from its top.
	subtitleGui->SetStateFloat( "bottom", OpenQ4Subtitles::CanvasBottom(
		static_cast<float>( renderSystem->GetScreenWidth( ) ) / Max( 1, renderSystem->GetScreenHeight( ) ),
		gameLocal.GetCamera( ) || player->GetPrivateCameraView( ), pitch, visibleLines ) );
	subtitleGui->StateChanged( gameLocal.time );
	const bool previous = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( true );
	subtitleGui->Redraw( gameLocal.time );
	renderSystem->SetUseUIViewportFor2D( previous );
}
